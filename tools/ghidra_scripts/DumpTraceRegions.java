// Dump only 68000 code ranges selected from executed emulator PCs.
// Arguments are start_address:byte_count pairs in hexadecimal.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Instruction;

public class DumpTraceRegions extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length == 0 || (args.length % 2) != 0) {
            println("usage: start_hex byte_count_hex [start_hex byte_count_hex ...]");
            return;
        }
        for (int i = 0; i < args.length; i += 2) {
            long start = Long.parseUnsignedLong(args[i].replaceFirst("^0[xX]", ""), 16);
            int count = Integer.parseInt(args[i + 1].replaceFirst("^0[xX]", ""), 16);
            Address a = toAddr(start), end = a.add(count);
            println("\nRANGE " + a + ".." + end);
            if (!currentProgram.getMemory().contains(a) || !currentProgram.getMemory().contains(end)) {
                println("OUTSIDE LOADED MEMORY");
                continue;
            }
            if (!disassemble(a)) println("DISASSEMBLY FAILED AT " + a);
            for (Address cursor = a; cursor.compareTo(end) < 0;) {
                Instruction inst = getInstructionAt(cursor);
                if (inst == null) {
                    println(cursor + ": <undefined>");
                    cursor = cursor.add(2);
                } else {
                    println(inst.getAddress() + ": " + inst.toString());
                    Address next = inst.getMaxAddress().next();
                    if (next.compareTo(cursor) <= 0) break;
                    cursor = next;
                }
            }
        }
    }
}
