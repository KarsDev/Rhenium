package me.kuwg.re.ast.nodes.struct;

import me.kuwg.re.ast.types.value.ValueNode;
import me.kuwg.re.compiler.CompilationContext;
import me.kuwg.re.compiler.struct.RDefaultStruct;
import me.kuwg.re.compiler.struct.RGenStruct;
import me.kuwg.re.compiler.struct.StructCompiler;
import me.kuwg.re.compiler.trait.TraitChecker;
import me.kuwg.re.compiler.variable.RParamValue;
import me.kuwg.re.error.errors.struct.RGenStructInitError;
import me.kuwg.re.error.errors.struct.RStructAccessError;
import me.kuwg.re.error.errors.struct.RStructUndefinedError;
import me.kuwg.re.type.TypeRef;

import java.util.ArrayList;
import java.util.List;
import java.util.Map;
import java.util.stream.IntStream;

public class StructInitNode extends ValueNode {
    private final String name;
    private final List<RParamValue> values;

    public StructInitNode(final String fileName, final int line, final String name, final List<RParamValue> values) {
        super(fileName, line);
        this.name = name;
        this.values = values;
    }

    @Override
    public void replaceGenerics(final Map<String, TypeRef> generics, final CompilationContext cctx) {
        values.forEach(v -> v.value().replaceGenerics(generics, cctx));
    }

    @Override
    public String compileAndGet(final CompilationContext cctx) {
        cctx.emit("; Struct initialization");

        RDefaultStruct struct = cctx.getStruct(name);
        if (struct == null) {
            return new RStructUndefinedError(name, fileName, line).raise();
        }

        if (struct.builtin()) {
            return new RStructAccessError("This struct can't be initialized: " + name, fileName, line).raise();
        }

        if (struct instanceof RGenStruct) {
            return new RGenStructInitError("Add generic types for generic struct initialization", fileName, line).raise();
        }

        TraitChecker.check(cctx, name, struct, Map.of(),
                (t, g) -> replaceGenericType(t, g, cctx), fileName, line);

        return StructCompiler.compile(fileName, line, cctx, struct, values, this);
    }

    @Override
    public void compile(final CompilationContext cctx) {
        compileAndGet(cctx);
    }

    @Override
    public void write(final StringBuilder sb, final String indent) {
        sb.append(indent).append("Struct Init: ").append(NEWLINE);
        sb.append(indent).append(TAB).append("Name: ").append(name).append(NEWLINE);
        sb.append(indent).append(TAB).append("Values: ").append(NEWLINE);
        values.forEach(v -> v.value().write(sb, indent + TAB + TAB));
    }

    @Override
    public StructInitNode clone() {
        List<RParamValue> valuesCloned = new ArrayList<>();
        IntStream.range(0, values.size()).forEach(i -> valuesCloned.add(i, values.get(i).clone()));
        return new StructInitNode(fileName, line, name, valuesCloned);
    }
}
