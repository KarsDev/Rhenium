package me.kuwg.re.ast.nodes.string;

import me.kuwg.re.ast.types.value.ValueNode;
import me.kuwg.re.compiler.CompilationContext;
import me.kuwg.re.type.TypeRef;
import me.kuwg.re.type.builtin.BuiltinTypes;

import java.nio.charset.StandardCharsets;
import java.util.HashMap;
import java.util.Map;

public class StringNode extends ValueNode {
    private static final Map<String, String> valueToGlobalName = new HashMap<>();
    private static int globalNameCounter = 0;
    private final String value;
    private final String globalName;

    public StringNode(final String fileName, final int line, final String value) {
        super(fileName, line, BuiltinTypes.STR.getType());
        this.value = value;

        String existing = valueToGlobalName.get(value);
        if (existing != null) {
            this.globalName = existing;
        } else {
            this.globalName = "@.str." + globalNameCounter++;
            valueToGlobalName.put(value, this.globalName);
        }
    }

    private int byteLength() {
        return value.getBytes(StandardCharsets.UTF_8).length + 1; // null terminator
    }

    private void ensureDeclared(final CompilationContext cctx) {
        if (cctx.declareOnce(globalName)) {
            cctx.declare(globalName + " = private unnamed_addr constant [" + byteLength()
                    + " x i8] c\"" + escapeForLLVM(value) + "\\00\"");
        }
    }

    @Override
    public String compileAndGet(final CompilationContext cctx) {
        ensureDeclared(cctx);

        String arrayType = "[" + byteLength() + " x i8]";
        String reg = cctx.nextRegister();
        cctx.emit(reg + " = getelementptr inbounds " + arrayType + ", " + arrayType + "* " + globalName + ", i32 0, i32 0");

        return reg;
    }

    @Override
    public boolean isConstant(final CompilationContext cctx) {
        return true;
    }

    @Override
    public String compileToConstant(final CompilationContext cctx) {
        ensureDeclared(cctx);

        String arrayType = "[" + byteLength() + " x i8]";
        return "getelementptr inbounds (" + arrayType + ", " + arrayType + "* " + globalName + ", i32 0, i32 0)";
    }

    @Override
    public ValueNode clone() {
        return this;
    }

    private String escapeForLLVM(String s) {
        StringBuilder sb = new StringBuilder();
        for (byte b : s.getBytes(StandardCharsets.UTF_8)) {
            int c = b & 0xFF;
            if (c < 32 || c > 126 || c == '"' || c == '\\') {
                sb.append(String.format("\\%02X", c));
            } else {
                sb.append((char) c);
            }
        }
        return sb.toString();
    }

    @Override
    public void replaceGenerics(final Map<String, TypeRef> generics, final CompilationContext cctx) {
    }

    @Override
    public void compile(final CompilationContext cctx) {
        compileAndGet(cctx);
    }

    @Override
    public void write(final StringBuilder sb, final String indent) {
        sb.append(indent).append("String: \"")
                .append(value.replace("\n", "\\n")
                        .replace("\r", "\\r")
                        .replace("\t", "\\t"))
                .append("\"").append(NEWLINE);
    }

    public String getValue() {
        return value;
    }
}
