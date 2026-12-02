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
    static constexpr COLORREF bg=RGB(23,27,30),panel=RGB(34,40,44),
        light=RGB(226,232,230),muted=RGB(157,173,169),accent=RGB(130,212,159),
        rail=RGB(60,74,72),display=RGB(14,29,24);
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
    static RECT tile(unsigned i){return box(16+194*int(i%4),128+100*int(i/4),186,90);}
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
    void draw(HDC dc) {
        auto p=visible();const auto& d=*p.definition;
        fill(dc,box(0,0,kWidth,kHeight),bg);
        text(dc,box(16,5,480,28),L"TROLLfx  ASR-10",light,22,true);
        text(dc,box(540,5,244,28),L"ES5510  /  FX UNIT",muted,13,true,DT_RIGHT);
        fill(dc,box(16,39,474,66),display);
        const auto slot=unsigned(d.slot);
        const auto title=(slot<10?L"0":L"")+std::to_wstring(slot)+L"  "+wide(d.name)+L"  v";
        text(dc,box(28,42,450,29),title,accent,22,true);
        const int v=factory_variations_verified(d.slot)?discrete(read(variation_id(d.slot)),unsigned(d.variation_count)):0;
        text(dc,box(28,72,450,25),factory_variations_verified(d.slot)?L"Variation "+std::to_wstring(v+1)+L"  "+wide(d.variation_names[v])+L"  v":L"Factory variations pending verification",accent,15);
        fill(dc,box(500,39,178,66),panel);
        text(dc,box(512,42,154,23),L"MIX  "+std::to_wstring(int(std::lround(read(kMix)*100)))+L"%",light,15,true);
        bar(dc,box(514,80,150,8),read(kMix));
        button(dc,box(688,39,96,66),read(kBypass)>=.5?L"BYPASSED":L"BYPASS",read(kBypass)>=.5);
        text(dc,box(16,106,760,19),L"EFFECT PARAMETERS",muted,12,true);
        for(unsigned i=0;i<p.count();++i){
            const auto r=tile(i);const auto& m=*p.control(i);const auto n=read(p.id(i));
            fill(dc,r,panel);
            text(dc,box(r.left+10,r.top+3,166,24),wide(display_label(d.slot,m)),light,12,true);
            std::wstring value=std::to_wstring(native_value(d.slot,m,n));
            if(!m.units.empty())value+=L" "+wide(m.units);
            text(dc,box(r.left+10,r.top+26,166,24),value,accent,19,true);
            bar(dc,box(r.left+14,r.top+65,158,8),n);
        }
        const auto active=discrete(read(kActive),kSlots.size()+1);
        const auto load=discrete(read(kLoad),4);
        std::wstring status;
        if(load==3)status=L"LOAD FAILED";
        else if(active==selected()+1)status=L"ACTIVE";
        else status=load==1?L"LOADING":L"WAITING";
        text(dc,box(16,440,320,32),status,load==3?RGB(238,142,133):accent,14,true);
        button(dc,box(488,440,76,32),L"<");
        text(dc,box(568,440,132,32),L"PAGE "+std::to_wstring(page_+1)+L" / "+std::to_wstring(page_count(d)),light,14,true,DT_CENTER);
        button(dc,box(708,440,76,32),L">");
    }
    void refresh(){
        const auto p=visible();
        std::array<double,kPageSize+6> next{};
        next[0]=read(kSelect);next[1]=read(kMix);next[2]=read(kBypass);
        next[3]=read(kActive);next[4]=read(kLoad);next[5]=factory_variations_verified(p.definition->slot)?read(variation_id(p.definition->slot)):0;
        for(unsigned i=0;i<p.count();++i)next[6+i]=read(p.id(i));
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
        if(variation&&!factory_variations_verified(d.slot))return;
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
        finish();dragging_=true;dragID_=id;dragRail_=r;
        owner_.beginEdit(id);SetCapture(hwnd_);drag(p);
    }
    void drag(POINT p){
        if(!dragging_)return;
        change(dragID_,double(p.x-dragRail_.left)/double(dragRail_.right-dragRail_.left));
    }
    void down(POINT p){
        auto page=visible();
        if(hit(p,box(16,39,474,33))){menu(false);return;}
        if(hit(p,box(16,72,474,33))){menu(true);return;}
        if(hit(p,box(500,39,178,66))){beginDrag(kMix,box(514,80,150,8),p);return;}
        if(hit(p,box(688,39,96,66))){clickEdit(kBypass,read(kBypass)>=.5?0:1);return;}
        if(hit(p,box(488,440,76,32))){if(page_)--page_;InvalidateRect(hwnd_,nullptr,FALSE);return;}
        if(hit(p,box(708,440,76,32))){if(page_+1<page_count(*page.definition))++page_;InvalidateRect(hwnd_,nullptr,FALSE);return;}
        for(unsigned i=0;i<page.count();++i){
            auto r=tile(i);
            if(hit(p,box(r.left,r.top+49,186,41))){beginDrag(page.id(i),box(r.left+14,r.top+65,158,8),p);return;}
        }
    }
    void wheel(POINT p,int delta){
        auto page=visible();const int direction=delta>0?1:-1;
        for(unsigned i=0;i<page.count();++i)if(hit(p,tile(i))){
            const auto& m=*page.control(i);
            if(guitar_cutoff(page.definition->slot,m)){
                const auto count=filter_revision::kGuitarCutoffHz.size();
                const int next=std::clamp(discrete(read(page.id(i)),count)+direction,0,int(count)-1);
                clickEdit(page.id(i),double(next)/double(count-1));return;
            }
            const auto value=native_value(m,read(page.id(i)));
            clickEdit(page.id(i),normalized(m,value+direction));return;
        }
        if(hit(p,box(500,39,178,66)))clickEdit(kMix,read(kMix)+direction*.01);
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
    bool dragging_=false;
    ID dragID_=0;
    RECT dragRail_{};
    std::array<double,kPageSize+6> snapshot_{};
    unsigned snapshotPage_=0;
    bool snapshotValid_=false;
};
}
#endif
