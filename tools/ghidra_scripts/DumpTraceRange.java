// Decode a bounded range selected from an original-OS execution trace.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Instruction;

public class DumpTraceRange extends GhidraScript {
    @Override public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length != 2) throw new IllegalArgumentException("start end (hex)");
        long start = Long.parseUnsignedLong(args[0].replaceFirst("^0[xX]", ""), 16);
        long end = Long.parseUnsignedLong(args[1].replaceFirst("^0[xX]", ""), 16);
        Address a = toAddr(start), stop = toAddr(end);
        while (a.compareTo(stop) < 0 && !monitor.isCancelled()) {
            Instruction i = getInstructionAt(a);
            if (i == null) {
                if (!disassemble(a)) { println(a + " <decode failed>"); a = a.add(2); continue; }
                i = getInstructionAt(a);
            }
            if (i == null) { a = a.add(2); continue; }
            println(String.format("%08x %s", a.getOffset(), i));
            a = i.getMaxAddress().add(1);
        }
    }
}
