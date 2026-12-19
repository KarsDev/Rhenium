package me.kuwg.re.ast.nodes.lambda;

import me.kuwg.re.ast.ASTNode;
import me.kuwg.re.compiler.CompilationContext;
import me.kuwg.re.compiler.capture.CaptureFrame;
import me.kuwg.re.compiler.variable.RVariable;
import me.kuwg.re.type.TypeRef;

import java.util.List;
import java.util.Map;

public class ClosureUnpackNode extends ASTNode {
    private final List<CaptureFrame.Capture> captures;

    public ClosureUnpackNode(final String fileName, final int line, final List<CaptureFrame.Capture> captures) {
        super(fileName, line);
        this.captures = captures;
    }

    public static TypeRef captureType(final CompilationContext cctx, final CaptureFrame.Capture c, final String fileName, final int line) {
        return ASTNode.evalType(c.source().type(), cctx, fileName, line);
    }

    public static String closureStruct(final CompilationContext cctx, final List<CaptureFrame.Capture> caps, final String fileName, final int line) {
        StringBuilder sb = new StringBuilder("{ ptr");
        for (CaptureFrame.Capture c : caps) {
            sb.append(", ").append(captureType(cctx, c, fileName, line).getLLVMName());
        }
        return sb.append(" }").toString();
    }

    @Override
    public void compile(final CompilationContext cctx) {
        if (captures.isEmpty()) return;

        cctx.emit("; Closure unpack");
        String st = closureStruct(cctx, captures, fileName, line);

        for (int i = 0; i < captures.size(); i++) {
            RVariable src = captures.get(i).source();
            TypeRef t = captureType(cctx, captures.get(i), fileName, line);

            String slot = cctx.nextRegister();
            cctx.emit(slot + " = getelementptr " + st + ", ptr %__closure, i32 0, i32 " + (i + 1));

            String value = cctx.nextRegister();
            cctx.emit(value + " = load " + t.getLLVMName() + ", ptr " + slot);

            cctx.addVariable(new RVariable(src.name(), src.mutable(), true, t, slot, value, null));
        }
    }

    @Override
    public void replaceGenerics(final Map<String, TypeRef> generics, final CompilationContext cctx) {
    }

    @Override
    public void write(final StringBuilder sb, final String indent) {
        sb.append(indent).append("Closure Unpack: ").append(captures.size()).append(" capture(s)\n");
    }

    @Override
    public ClosureUnpackNode clone() {
        return new ClosureUnpackNode(fileName, line, captures);
    }
}