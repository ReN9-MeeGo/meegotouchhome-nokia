import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.*;
import java.io.*;
// addr size name for every function in .text
public class FuncList extends GhidraScript {
  public void run() throws Exception {
    PrintWriter pw = new PrintWriter(new FileWriter(getScriptArgs()[0]));
    for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
      if (f.isExternal() || f.isThunk() && f.getBody().getNumAddresses() == 0) continue;
      pw.println(String.format("%08x %d %s", f.getEntryPoint().getOffset(),
        f.getBody().getNumAddresses(), f.getName()));
    }
    pw.close();
  }
}
