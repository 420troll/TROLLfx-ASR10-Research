// Disassemble instruction addresses proven by the emulator trace.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.mem.MemoryAccessException;

public class DumpTracePCs extends GhidraScript {
    @Override public void run() throws Exception {
        for (String text : getScriptArgs()) {
            long raw = Long.parseUnsignedLong(text.replaceFirst("^0[xX]", ""), 16);
            Address a = toAddr(raw);
            boolean made = getInstructionAt(a) != null || disassemble(a);
            Instruction i = getInstructionAt(a);
            String bytes;
            try { bytes = bytesAt(a, 4); } catch (MemoryAccessException e) { bytes = "<unreadable>"; }
            println(String.format("%08x bytes=%s %s", raw, bytes,
                made && i != null ? i.toString() : "<decode failed>"));
        }
    }
    private String bytesAt(Address a, int n) throws Exception {
        byte[] b = new byte[n]; currentProgram.getMemory().getBytes(a,b);
        StringBuilder s=new StringBuilder(); for(byte x:b)s.append(String.format("%02x",x&255)); return s.toString();
    }
}
