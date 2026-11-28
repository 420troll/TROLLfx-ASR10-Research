// Decode a set of bounded ranges selected from original-OS dispatch evidence.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Instruction;

public class DumpTraceRanges extends GhidraScript {
    @Override public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length == 0 || args.length % 2 != 0)
            throw new IllegalArgumentException("start end [start end ...] (hex)");
        for (int n = 0; n < args.length; n += 2) {
            long start = Long.parseUnsignedLong(args[n].replaceFirst("^0[xX]", ""), 16);
            long end = Long.parseUnsignedLong(args[n + 1].replaceFirst("^0[xX]", ""), 16);
            Address a = toAddr(start), stop = toAddr(end);
            clearListing(a, stop.subtract(1));
            println(String.format("RANGE %08x..%08x", start, end));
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
}
