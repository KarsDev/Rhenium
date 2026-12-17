package me.kuwg.re.ast.nodes.async;

import me.kuwg.re.ast.nodes.blocks.BlockNode;
import me.kuwg.re.ast.types.value.ValueNode;
import me.kuwg.re.compiler.CompilationContext;
import me.kuwg.re.compiler.variable.RVariable;
import me.kuwg.re.type.TypeRef;
import me.kuwg.re.type.builtin.BuiltinTypes;
import me.kuwg.re.type.struct.StructType;

import java.util.ArrayList;
import java.util.List;
import java.util.Map;
import java.util.stream.Collectors;

public class AsyncDeclarationNode extends ValueNode {
    private static final TypeRef THREAD_TYPE;

    static {
        List<TypeRef> ft = new ArrayList<>();
        ft.add(BuiltinTypes.ANYPTR.getType());
        THREAD_TYPE = new StructType("Thread", ft);
    }

    private TypeRef returnType;
    private final BlockNode block;

    public AsyncDeclarationNode(final String fileName, final int line, final TypeRef returnType, final BlockNode block) {
        super(fileName, line, THREAD_TYPE);
        this.returnType = returnType;
        this.block = block;
    }

    @Override
    public void replaceGenerics(final Map<String, TypeRef> generics, final CompilationContext cctx) {
        returnType = replaceGenericType(returnType, generics, cctx);
        block.replaceGenerics(generics, cctx);
    }

    @Override
    public String compileAndGet(final CompilationContext cctx) {
        final String wrapperName = "AsyncCompilationFunction" + cctx.nextRegister().substring(1);
        final String innerName = wrapperName + "_inner";
        final boolean isVoid = returnType == BuiltinTypes.NONE.getType();
        final String retType = isVoid ? "void" : returnType.getLLVMName();

        final var outerScopes = cctx.detachScopes();
        cctx.pushFunctionBody();
        cctx.pushScope();
        final var frame = cctx.pushCaptureFrame(outerScopes);
        cctx.pushDestructorScope();

        block.clone().compile(cctx);

        String body = cctx.popFunctionBody();
        if (isTerminated(body)) {
            cctx.discardDestructorScope();
        } else {
            cctx.pushFunctionBody();
            cctx.popDestructorScope();
            cctx.emit(isVoid ? "ret void" : "unreachable");
            body += cctx.popFunctionBody();
        }

        cctx.popCaptureFrame();
        cctx.popScope();
        cctx.restoreScopes(outerScopes);

        final var captures = frame.captures();
        final String envType = captures.stream()
                .map(c -> fieldType(c.source()))
                .collect(Collectors.joining(", ", "{ ", " }"));

        cctx.declare("; Async function declaration");
        cctx.declare("define " + retType + " @" + innerName + "(i8* %env.raw) {");
        cctx.declare("entry:");
        if (!captures.isEmpty()) {
            cctx.declare("  %env = bitcast i8* %env.raw to " + toPtr(envType));
            for (int i = 0; i < captures.size(); i++) {
                final RVariable source = captures.get(i).source();
                final String addr = captures.get(i).local().addrReg();
                final String slot = source.addressBacked() ? addr + ".slot" : addr;

                cctx.declare("  " + slot + " = getelementptr " + envType + ", "
                        + toPtr(envType) + " %env, i32 0, i32 " + i);

                if (source.addressBacked()) {
                    final String type = fieldType(source);
                    cctx.declare("  " + addr + " = load " + type + ", " + toPtr(type) + " " + slot);
                }
            }
        }
        cctx.declare(body + "}");

        cctx.declare("define i8* @" + wrapperName + "(i8* %env) {");
        cctx.declare("entry:");

        if (isVoid) {
            cctx.declare("  call void @" + innerName + "(i8* %env)");
            cctx.declare("  ret i8* null");
        } else {
            final String val = cctx.nextRegister();

            cctx.declare("  " + val + " = call " + retType + " @" + innerName + "(i8* %env)");

            final long size = returnType.getSize();
            final String mem = cctx.nextRegister();

            cctx.declare("  " + mem + " = call i8* @malloc(i64 " + size + ")");

            final String casted = cctx.nextRegister();

            cctx.declare("  " + casted + " = bitcast i8* " + mem + " to " + toPtr(retType));
            cctx.declare("  store " + retType + " " + val + ", " + toPtr(retType) + " " + casted);
            cctx.declare("  ret i8* " + mem);
        }
        cctx.declare("}");

        cctx.addIR("declare i8* @rhenium_spawn(i8*, i8*)");

        cctx.emit("; Async declaration");
        String env = "null";

        if (!captures.isEmpty()) {
            env = cctx.nextRegister();
            cctx.emit(env + " = call i8* @malloc(i64 ptrtoint (" + toPtr(envType) + " getelementptr ("
                    + envType + ", " + toPtr(envType) + " null, i32 1) to i64))");

            final String typedEnv = cctx.nextRegister();
            cctx.emit(typedEnv + " = bitcast i8* " + env + " to " + toPtr(envType));

            for (int i = 0; i < captures.size(); i++) {
                final RVariable source = captures.get(i).source();
                final String type = fieldType(source);
                final String value = source.addressBacked() ? source.addrReg() : source.valueReg();

                final String slot = cctx.nextRegister();
                cctx.emit(slot + " = getelementptr " + envType + ", " + toPtr(envType) + " " + typedEnv + ", i32 0, i32 " + i);
                cctx.emit("store " + type + " " + value + ", " + toPtr(type) + " " + slot);
            }
        }

        final String fnPtr = cctx.nextRegister();
        cctx.emit(fnPtr + " = bitcast i8* (i8*)* @" + wrapperName + " to i8*");

        final String handle = cctx.nextRegister();
        cctx.emit(handle + " = call i8* @rhenium_spawn(i8* " + fnPtr + ", i8* " + env + ")");

        final String threadValue = cctx.nextRegister();
        cctx.emit(threadValue + " = insertvalue " + THREAD_TYPE.getLLVMName() + " undef, i8* " + handle + ", 0");

        setType(THREAD_TYPE);
        return threadValue;
    }

    private String fieldType(final RVariable v) {
        final String type = v.type().getLLVMName();
        return v.addressBacked() ? toPtr(type).strip() : type;
    }

    private static boolean isTerminated(final String body) {
        final String last = body.lines()
                .map(String::strip)
                .filter(l -> !l.isEmpty() && !l.startsWith(";"))
                .reduce("", (a, b) -> b);
        return last.startsWith("ret ") || last.startsWith("br ") || last.equals("unreachable");
    }

    @Override
    public void compile(final CompilationContext cctx) {
        compileAndGet(cctx);
    }

    @Override
    public void write(final StringBuilder sb, final String indent) {
        sb.append(indent).append("Async Declaration: ").append(NEWLINE);
        block.write(sb, indent + TAB);
    }

    @Override
    public AsyncDeclarationNode clone() {
        return new AsyncDeclarationNode(fileName, line, returnType, block.clone());
    }
}
