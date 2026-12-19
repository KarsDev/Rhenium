package me.kuwg.re.ast.nodes.lambda;

import me.kuwg.re.ast.nodes.blocks.BlockNode;
import me.kuwg.re.ast.nodes.blocks.ReturnNode;
import me.kuwg.re.ast.nodes.function.declaration.FunctionDeclarationNode;
import me.kuwg.re.ast.nodes.function.declaration.FunctionParameter;
import me.kuwg.re.ast.types.value.ValueNode;
import me.kuwg.re.compiler.CompilationContext;
import me.kuwg.re.compiler.capture.CaptureFrame;
import me.kuwg.re.compiler.variable.RVariable;
import me.kuwg.re.type.TypeRef;
import me.kuwg.re.type.builtin.BuiltinTypes;
import me.kuwg.re.type.lambda.LambdaType;
import me.kuwg.re.type.ptr.PointerType;

import java.util.ArrayList;
import java.util.List;
import java.util.Map;

public class LambdaDeclarationNode extends ValueNode {
    private final List<FunctionParameter> params;
    private final ValueNode func;

    public LambdaDeclarationNode(final String fileName, final int line, final List<FunctionParameter> params, final ValueNode func) {
        super(fileName, line);
        this.params = params;
        this.func = func;
    }

    @Override
    public void compile(final CompilationContext cctx) {
        compileAndGet(cctx);
    }

    @Override
    public String compileAndGet(final CompilationContext cctx) {
        cctx.declare("; Lambda declaration");
        ValueNode cloned = func.clone();

        var outer = cctx.detachScopes();
        CaptureFrame frame;
        TypeRef returnType;
        try {
            cctx.pushScope();
            frame = cctx.pushCaptureFrame(outer);
            cctx.pushFunctionBody();
            try {
                for (final FunctionParameter param : params) {
                    cctx.addVariable(new RVariable(param.name(), param.mutable(), false, param.type(), "tva", "tvr", null));
                }
                cloned.compile(cctx);
                returnType = cloned.getType();
            } finally {
                cctx.popFunctionBody();
                cctx.popCaptureFrame();
                cctx.popScope();
            }
        } finally {
            cctx.restoreScopes(outer);
        }

        final List<CaptureFrame.Capture> caps = frame.captures();

        String lambdaName = "__lambda_" + System.identityHashCode(this);

        List<FunctionParameter> fnParams = new ArrayList<>(params.size() + 1);
        fnParams.add(new FunctionParameter("__closure", false, new PointerType(BuiltinTypes.INT.getType())));
        fnParams.addAll(params);

        BlockNode block = new BlockNode(fileName, List.of(
                new ClosureUnpackNode(fileName, line, caps),
                returnType == BuiltinTypes.NONE.getType() ? func : new ReturnNode(fileName, line, func)
        ));

        FunctionDeclarationNode fn = new FunctionDeclarationNode(fileName, line, false, lambdaName, fnParams, returnType, block);
        fn.compile(cctx);

        setType(new LambdaType(params.stream().map(FunctionParameter::type).toList(), returnType));

        String rawName = fn.getLLVMName();
        if (rawName.startsWith("\"") && rawName.endsWith("\"")) {
            rawName = rawName.substring(1, rawName.length() - 1);
        }
        final String fnSym = "@" + FunctionDeclarationNode.llvmSymbol(rawName);

        if (caps.isEmpty()) {
            String closureSym = "@" + FunctionDeclarationNode.llvmSymbol(rawName + ".closure");
            cctx.addIR(closureSym + " = private constant { ptr } { ptr " + fnSym + " }");
            return closureSym;
        }

        final String st = ClosureUnpackNode.closureStruct(cctx, caps, fileName, line);

        String sizePtr = cctx.nextRegister();
        String size = cctx.nextRegister();
        String raw = cctx.nextRegister();

        cctx.emit("; Closure allocation");
        cctx.emit(sizePtr + " = getelementptr " + st + ", ptr null, i32 1");
        cctx.emit(size + " = ptrtoint ptr " + sizePtr + " to i64");
        cctx.emit(raw + " = call ptr @malloc(i64 " + size + ")");
        cctx.emit("store ptr " + fnSym + ", ptr " + raw);

        for (int i = 0; i < caps.size(); i++) {
            RVariable src = caps.get(i).source();
            TypeRef t = ClosureUnpackNode.captureType(cctx, caps.get(i), fileName, line);

            String value;
            if (src.mutable()) {
                value = cctx.nextRegister();
                cctx.emit(value + " = load " + t.getLLVMName() + ", ptr " + src.addrReg());
            } else {
                value = src.valueReg();
            }

            String slot = cctx.nextRegister();
            cctx.emit(slot + " = getelementptr " + st + ", ptr " + raw + ", i32 0, i32 " + (i + 1));
            cctx.emit("store " + t.getLLVMName() + " " + value + ", ptr " + slot);
        }

        return raw;
    }

    @Override
    public LambdaDeclarationNode clone() {
        return new LambdaDeclarationNode(fileName, line, new ArrayList<>(params), func.clone());
    }

    @Override
    public void replaceGenerics(final Map<String, TypeRef> generics, final CompilationContext cctx) {
        params.replaceAll(param -> new FunctionParameter(param.name(), param.mutable(), replaceGenericType(param.type(), generics, cctx)));
        func.replaceGenerics(generics, cctx);
    }

    @Override
    public void write(final StringBuilder sb, final String indent) {
        sb.append(indent).append("Lambda Declaration:").append(NEWLINE).append(indent).append(TAB).append("Params: ").append(params).append(NEWLINE).append(indent).append(TAB).append("Value: ").append(NEWLINE);
        func.write(sb, indent + TAB + TAB);
    }
}
