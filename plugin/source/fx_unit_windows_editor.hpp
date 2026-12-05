// SPDX-License-Identifier: GPL-3.0-only
// Native HWND editor. No WebView, JUCE, graphics assets or extra runtime.
#pragma once
#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include "public.sdk/source/common/pluginview.h"
#include "public.sdk/source/vst/vsteditcontroller.h"
#include "trollfx/fx_unit_editor_model.hpp"
#include <cstring>
#include <string>
namespace trollfx::es5510::fx_unit::editor {
class WindowsView final: public Steinberg::CPluginView {
    using Controller=Steinberg::Vst::EditController;
    using ID=Steinberg::Vst::ParamID;
    using Rect=Steinberg::ViewRect;
    using Result=Steinberg::tresult;
    static constexpr COLORREF bg=RGB(23,29,37),panel=RGB(39,48,60),
        light=RGB(226,232,230),muted=RGB(157,173,169),accent=RGB(131,226,202),
        rail=RGB(70,83,96),display=RGB(12,30,32);
public:
    explicit WindowsView(Controller& owner):owner_(owner) {
        owner_.addRef();
        setRect(Rect(0,0,kWidth,kHeight));
    }
    ~WindowsView() override {close();owner_.release();}
    Result PLUGIN_API isPlatformTypeSupported(Steinberg::FIDString type) override {
        return type&&std::strcmp(type,Steinberg::kPlatformTypeHWND)==0?
            Steinberg::kResultTrue:Steinberg::kResultFalse;
    }
    Result PLUGIN_API attached(void* parent,Steinberg::FIDString type) override {
        if(hwnd_||!parent||isPlatformTypeSupported(type)!=Steinberg::kResultTrue)
            return Steinberg::kResultFalse;
        static int moduleAnchor=0;
        if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|
            GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(&moduleAnchor),&module_))return Steinberg::kResultFalse;
        class_=L"TROLLfxASR10Editor_"+std::to_wstring(reinterpret_cast<UINT_PTR>(this));
        WNDCLASSEXW wc{};wc.cbSize=sizeof(wc);wc.hInstance=module_;
        wc.lpfnWndProc=&windowProc;wc.lpszClassName=class_.c_str();
        wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
        if(!RegisterClassExW(&wc)){class_.clear();return Steinberg::kResultFalse;}
        hwnd_=CreateWindowExW(0,class_.c_str(),L"TROLLfx ASR-10",WS_CHILD|WS_VISIBLE|WS_CLIPCHILDREN,
            0,0,getRect().getWidth(),getRect().getHeight(),
            static_cast<HWND>(parent),nullptr,module_,this);
        if(!hwnd_){close();return Steinberg::kResultFalse;}
        SetTimer(hwnd_,1,50,nullptr);
        return CPluginView::attached(parent,type);
    }
    Result PLUGIN_API removed() override {close();return CPluginView::removed();}
    Result PLUGIN_API onSize(Rect* size) override {
        if(!size)return Steinberg::kInvalidArgument;
        if(hwnd_)MoveWindow(hwnd_,0,0,size->getWidth(),size->getHeight(),TRUE);
        return CPluginView::onSize(size);
    }
private:
    static RECT box(int x,int y,int w,int h){return RECT{x,y,x+w,y+h};}
    static bool hit(POINT p,RECT r){return p.x>=r.left&&p.x<r.right&&p.y>=r.top&&p.y<r.bottom;}
    static RECT tile(unsigned i){return box(16+194*int(i%4),218+100*int(i/4),186,90);}
    static RECT busTile(unsigned i){return box(16+260*int(i),112,252,80);}
    static COLORREF busColor(unsigned i){return i==0?RGB(121,173,207):i==1?RGB(131,197,175):RGB(199,177,141);}
    static std::wstring wide(std::string_view s){return std::wstring(s.begin(),s.end());}
    static void fill(HDC dc,RECT r,COLORREF color){
        HBRUSH b=CreateSolidBrush(color);FillRect(dc,&r,b);DeleteObject(b);
    }
    static void text(HDC dc,RECT r,const std::wstring& s,COLORREF color,int size=15,bool bold=false,UINT align=DT_LEFT){
        HFONT font=CreateFontW(-size,0,0,0,bold?FW_SEMIBOLD:FW_NORMAL,FALSE,FALSE,FALSE,
            DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        auto old=SelectObject(dc,font);SetTextColor(dc,color);SetBkMode(dc,TRANSPARENT);
        DrawTextW(dc,s.c_str(),int(s.size()),&r,align|DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX);
        SelectObject(dc,old);DeleteObject(font);
    }
    double read(ID id)const noexcept {
        const auto value=owner_.getParamNormalized(id);
        return std::isfinite(value)?std::clamp(value,0.0,1.0):0.0;
    }
    int selected()const noexcept{return discrete(read(kSelect),kSlots.size());}
    Page visible() {
        const auto* d=find(kSlots[selected()]);
        if(d!=lastDefinition_){finish();lastDefinition_=d;page_=0;}
        if(page_>=page_count(*d))page_=0;
        return {d,page_};
    }
    void change(ID id,double v){
        v=std::clamp(v,0.0,1.0);
        owner_.setParamNormalized(id,v);
        owner_.performEdit(id,v);
        InvalidateRect(hwnd_,nullptr,FALSE);
    }
    void clickEdit(ID id,double v){owner_.beginEdit(id);change(id,v);owner_.endEdit(id);}
    void finish(){
        if(dragging_){const auto id=dragID_;dragging_=false;owner_.endEdit(id);}
        if(hwnd_&&GetCapture()==hwnd_)ReleaseCapture();
    }
    void close(){
        finish();
        if(hwnd_){KillTimer(hwnd_,1);DestroyWindow(hwnd_);hwnd_=nullptr;}
        if(!class_.empty()){UnregisterClassW(class_.c_str(),module_);class_.clear();}
    }
    POINT logical(POINT p) const {
        RECT r{};GetClientRect(hwnd_,&r);
        return {LONG(p.x*int(kWidth)/std::max(1L,r.right)),LONG(p.y*int(kHeight)/std::max(1L,r.bottom))};
    }
    void button(HDC dc,RECT r,const std::wstring& label,bool on=false){
        fill(dc,r,on?display:panel);text(dc,r,label,on?accent:light,15,true,DT_CENTER);
    }
    void bar(HDC dc,RECT r,double value){
        fill(dc,r,rail);RECT filled=r;
        filled.right=r.left+LONG((r.right-r.left)*std::clamp(value,0.0,1.0));
        if(filled.right>filled.left)fill(dc,filled,accent);
        const int x=int(filled.right);
        fill(dc,box(x-3,r.top-4,6,r.bottom-r.top+8),light);
    }
    void knob(HDC dc,int x,int y,double n,COLORREF color){
        HBRUSH b=CreateSolidBrush(RGB(24,31,40));
        HPEN pen=CreatePen(PS_SOLID,2,rail);
        auto oldB=SelectObject(dc,b);auto oldP=SelectObject(dc,pen);
        Ellipse(dc,x-22,y-22,x+22,y+22);
        SelectObject(dc,oldP);DeleteObject(pen);
        const double a=(std::clamp(n,0.0,1.0)*270.0-135.0)*3.141592653589793/180.0;
        pen=CreatePen(PS_SOLID,3,color);oldP=SelectObject(dc,pen);
        MoveToEx(dc,x+int(10*std::sin(a)),y-int(10*std::cos(a)),nullptr);
        LineTo(dc,x+int(19*std::sin(a)),y-int(19*std::cos(a)));
        SelectObject(dc,oldP);SelectObject(dc,oldB);DeleteObject(pen);DeleteObject(b);
    }
    void draw(HDC dc) {
        auto p=visible();const auto& d=*p.definition;
        fill(dc,box(0,0,kWidth,kHeight),bg);
        text(dc,box(16,5,480,28),L"TROLLfx  ARR-50",light,22,true);
        text(dc,box(540,5,244,28),L"ES5510  /  50 PROGRAMS",muted,13,true,DT_RIGHT);
        fill(dc,box(16,39,474,66),display);
        const auto slot=unsigned(d.slot);
        const auto title=(slot<10?L"0":L"")+std::to_wstring(slot)+L"  "+wide(d.name)+L"  v";
        text(dc,box(28,42,450,29),title,accent,22,true);
        const int v=display_presets_available(d.slot)?discrete(read(variation_id(d.slot)),unsigned(d.variation_count)):0;
        text(dc,box(28,72,450,25),display_presets_available(d.slot)?L"Captured "+std::to_wstring(v+1)+L"  "+wide(d.variation_names[v])+L"  v":L"Factory variations pending verification",accent,15);
        fill(dc,box(500,39,178,66),panel);
        text(dc,box(510,42,158,25),L"WET / DRY",accent,15,true,DT_CENTER);
        text(dc,box(510,69,158,25),std::to_wstring(int(std::lround(read(kMix)*100)))+L"% Wet",light,17,true,DT_CENTER);
        button(dc,box(688,39,96,66),read(kBypass)>=.5?L"BYPASSED":L"BYPASS",read(kBypass)>=.5);
        for(unsigned bus=0;bus<3;++bus){
            const auto r=busTile(bus);
            const bool enabled=bus_enabled(d.slot,bus);
            const auto c=enabled?busColor(bus):muted;
            const auto n=read(send_id(d.slot,bus));
            fill(dc,r,panel);
            text(dc,box(r.left+10,r.top+3,232,21),L"BUS "+std::to_wstring(bus+1)+L"  INPUT",c,13,true);
            text(dc,box(r.left+10,r.top+25,232,19),wide(bus_description(d.slot,bus)),light,13);
            if(enabled){
                bar(dc,box(r.left+12,r.top+58,158,7),n);
                text(dc,box(r.left+177,r.top+45,65,28),std::to_wstring(int(std::lround(n*100)))+L"%",c,17,true,DT_RIGHT);
            }else text(dc,box(r.left+10,r.top+48,232,24),L"INACTIVE",muted,12,true);
        }
        text(dc,box(16,196,760,20),L"PROGRAM PARAMETERS  /  DRAG KNOBS OR SCROLL",muted,12,true);
        for(unsigned i=0;i<p.count();++i){
            const auto r=tile(i);const auto& m=*p.control(i);const auto n=read(p.id(i));
            fill(dc,r,panel);
            text(dc,box(r.left+10,r.top+3,166,24),wide(display_label(d.slot,m)),light,12,true);
            const int native=native_value(d.slot,m,n);
            std::wstring value;
            if(m.id=="decay"&&original_decay::table(d.slot)){
                value=std::to_wstring(native/100)+L"."+(native%100<10?L"0":L"")+std::to_wstring(native%100)+L" s";
            }else{
                value=std::to_wstring(native);
                if(!m.units.empty())value+=L" "+wide(m.units);
            }
            knob(dc,r.left+38,r.top+59,n,accent);
            text(dc,box(r.left+68,r.top+38,110,42),value,accent,19,true);
        }
        const auto active=discrete(read(kActive),kSlots.size()+1);
        const auto load=discrete(read(kLoad),4);
        std::wstring status;
        if(load==3)status=L"LOAD FAILED";
        else if(active==selected()+1)status=L"ACTIVE";
        else status=load==1?L"LOADING":L"WAITING";
        text(dc,box(16,526,320,32),status,load==3?RGB(238,142,133):accent,14,true);
        button(dc,box(488,526,76,32),L"<");
        text(dc,box(568,526,132,32),L"PAGE "+std::to_wstring(page_+1)+L" / "+std::to_wstring(page_count(d)),light,14,true,DT_CENTER);
        button(dc,box(708,526,76,32),L">");
    }
    void refresh(){
        const auto p=visible();
        std::array<double,kPageSize+9> next{};
        next[0]=read(kSelect);next[1]=read(kMix);next[2]=read(kBypass);
        next[3]=read(kActive);next[4]=read(kLoad);next[5]=display_presets_available(p.definition->slot)?read(variation_id(p.definition->slot)):0;
        for(unsigned i=0;i<p.count();++i)next[9+i]=read(p.id(i));
        for(unsigned b=0;b<3;++b)next[6+b]=read(send_id(p.definition->slot,b));
        if(!snapshotValid_||next!=snapshot_||snapshotPage_!=page_){
            snapshot_=next;snapshotPage_=page_;snapshotValid_=true;
            InvalidateRect(hwnd_,nullptr,FALSE);
        }
    }
    void paint(){
        PAINTSTRUCT ps{};HDC target=BeginPaint(hwnd_,&ps);
        RECT r{};GetClientRect(hwnd_,&r);
        const int w=int(r.right),h=int(r.bottom);
        if(w>0&&h>0){
            HDC mem=CreateCompatibleDC(target);
            HBITMAP bmp=mem?CreateCompatibleBitmap(target,w,h):nullptr;
            if(bmp){
                auto old=SelectObject(mem,bmp);
                SetMapMode(mem,MM_ANISOTROPIC);SetWindowExtEx(mem,kWidth,kHeight,nullptr);SetViewportExtEx(mem,w,h,nullptr);
                draw(mem);
                SetMapMode(mem,MM_TEXT);BitBlt(target,0,0,w,h,mem,0,0,SRCCOPY);
                SelectObject(mem,old);DeleteObject(bmp);
            }
            if(mem)DeleteDC(mem);
        }
        EndPaint(hwnd_,&ps);
    }
    void menu(bool variation){
        finish();auto p=visible();const auto& d=*p.definition;
        if(variation&&!display_presets_available(d.slot))return;
        HMENU menu=CreatePopupMenu();if(!menu)return;
        const unsigned count=variation?unsigned(d.variation_count):unsigned(kSlots.size());
        const auto id=variation?variation_id(d.slot):kSelect;
        const auto selected=discrete(read(id),count);
        for(unsigned i=0;i<count;++i){
            if(!variation&&i&&i%10==0)AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
            std::wstring label=variation?wide(d.variation_names[i]):
                std::to_wstring(unsigned(kSlots[i]))+L"  "+wide(find(kSlots[i])->name);
            AppendMenuW(menu,MF_STRING|(int(i)==selected?MF_CHECKED:0),i+1,label.c_str());
        }
        POINT pt{};GetCursorPos(&pt);
        const auto command=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY|TPM_RIGHTBUTTON,pt.x,pt.y,0,hwnd_,nullptr);
        DestroyMenu(menu);
        if(command&&command<=count&&count>1)clickEdit(id,double(command-1)/double(count-1));
    }
    void beginDrag(ID id,RECT r,POINT p){
        finish();dragging_=true;dragID_=id;dragRail_=r;knobDrag_=false;
        owner_.beginEdit(id);SetCapture(hwnd_);drag(p);
    }
    void beginKnob(ID id,POINT p){
        finish();dragging_=true;dragID_=id;knobDrag_=true;dragStart_=p;dragValue_=read(id);
        owner_.beginEdit(id);SetCapture(hwnd_);
    }
    void drag(POINT p){
        if(!dragging_)return;
        if(knobDrag_){change(dragID_,dragValue_+double(dragStart_.y-p.y)/150.0);return;}
        change(dragID_,double(p.x-dragRail_.left)/double(dragRail_.right-dragRail_.left));
    }
    void down(POINT p){
        auto page=visible();
        if(hit(p,box(16,39,474,33))){menu(false);return;}
        if(hit(p,box(16,72,474,33))){menu(true);return;}
        for(unsigned b=0;b<3;++b)if(bus_enabled(page.definition->slot,b)&&hit(p,busTile(b))){const auto r=busTile(b);beginDrag(send_id(page.definition->slot,b),box(r.left+12,r.top+58,158,7),p);return;}
        if(hit(p,box(500,39,178,66))){beginKnob(kMix,p);return;}
        if(hit(p,box(688,39,96,66))){clickEdit(kBypass,read(kBypass)>=.5?0:1);return;}
        if(hit(p,box(488,526,76,32))){if(page_)--page_;InvalidateRect(hwnd_,nullptr,FALSE);return;}
        if(hit(p,box(708,526,76,32))){if(page_+1<page_count(*page.definition))++page_;InvalidateRect(hwnd_,nullptr,FALSE);return;}
        for(unsigned i=0;i<page.count();++i){
            auto r=tile(i);
            if(hit(p,r)){beginKnob(page.id(i),p);return;}
        }
    }
    void wheel(POINT p,int delta){
        auto page=visible();const int direction=delta>0?1:-1;
        if(hit(p,box(500,39,178,66))){clickEdit(kMix,read(kMix)+direction*.01);return;}
        for(unsigned i=0;i<page.count();++i)if(hit(p,tile(i))){
            const auto& m=*page.control(i);
            if(m.id=="decay"&&original_decay::table(page.definition->slot)){
                const int next=std::clamp(discrete(read(page.id(i)),128)+direction,0,127);
                clickEdit(page.id(i),double(next)/127.0);return;
            }
            if(guitar_cutoff(page.definition->slot,m)){
                const auto count=filter_revision::kGuitarCutoffHz.size();
                const int next=std::clamp(discrete(read(page.id(i)),count)+direction,0,int(count)-1);
                clickEdit(page.id(i),double(next)/double(count-1));return;
            }
            const auto value=native_value(m,read(page.id(i)));
            clickEdit(page.id(i),normalized(m,value+direction));return;
        }
        for(unsigned b=0;b<3;++b)if(bus_enabled(page.definition->slot,b)&&hit(p,busTile(b))){auto id=send_id(page.definition->slot,b);clickEdit(id,read(id)+direction*.01);return;}
    }
    static LRESULT CALLBACK windowProc(HWND hwnd,UINT message,WPARAM wp,LPARAM lp){
        auto* self=reinterpret_cast<WindowsView*>(GetWindowLongPtrW(hwnd,GWLP_USERDATA));
        if(message==WM_NCCREATE){
            const auto* cs=reinterpret_cast<CREATESTRUCTW*>(lp);
            self=static_cast<WindowsView*>(cs->lpCreateParams);
            SetWindowLongPtrW(hwnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(self));
            self->hwnd_=hwnd;
        }
        if(!self)return DefWindowProcW(hwnd,message,wp,lp);
        const POINT raw{LONG(short(LOWORD(lp))),LONG(short(HIWORD(lp)))};
        switch(message){
        case WM_ERASEBKGND:return 1;
        case WM_PAINT:self->paint();return 0;
        case WM_TIMER:self->refresh();return 0;
        case WM_LBUTTONDOWN:self->down(self->logical(raw));return 0;
        case WM_MOUSEMOVE:if(self->dragging_)self->drag(self->logical(raw));return 0;
        case WM_LBUTTONUP:self->finish();return 0;
        case WM_CAPTURECHANGED:self->finish();return 0;
        case WM_MOUSEWHEEL:{POINT p=raw;ScreenToClient(hwnd,&p);self->wheel(self->logical(p),GET_WHEEL_DELTA_WPARAM(wp));return 0;}
        case WM_NCDESTROY:self->finish();KillTimer(hwnd,1);SetWindowLongPtrW(hwnd,GWLP_USERDATA,0);self->hwnd_=nullptr;break;
        }
        return DefWindowProcW(hwnd,message,wp,lp);
    }
    Controller& owner_;
    HWND hwnd_=nullptr;
    HINSTANCE module_=nullptr;
    std::wstring class_;
    const Definition* lastDefinition_=nullptr;
    unsigned page_=0;
    bool dragging_=false,knobDrag_=false;
    POINT dragStart_{};
    double dragValue_=0.0;
    ID dragID_=0;
    RECT dragRail_{};
    std::array<double,kPageSize+9> snapshot_{};
    unsigned snapshotPage_=0;
    bool snapshotValid_=false;
};
}
#endif
