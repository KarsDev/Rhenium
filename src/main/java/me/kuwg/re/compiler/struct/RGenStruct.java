package me.kuwg.re.compiler.struct;

import me.kuwg.re.ast.ASTNode;
import me.kuwg.re.ast.nodes.blocks.BlockNode;
import me.kuwg.re.ast.nodes.function.declaration.BuiltinFunctionDeclarationNode;
import me.kuwg.re.ast.nodes.function.declaration.FunctionDeclarationNode;
import me.kuwg.re.ast.nodes.function.declaration.FunctionParameter;
import me.kuwg.re.ast.nodes.struct.StructImplNode;
import me.kuwg.re.compiler.CompilationContext;
import me.kuwg.re.compiler.function.RFunction;
import me.kuwg.re.compiler.generic.TypeParameter;
import me.kuwg.re.compiler.variable.RStructField;
import me.kuwg.re.error.errors.RInternalError;
import me.kuwg.re.error.errors.struct.RGenStructInitError;
import me.kuwg.re.type.TypeRef;
import me.kuwg.re.type.builtin.BuiltinTypes;
import me.kuwg.re.type.ptr.PointerType;
import me.kuwg.re.type.struct.GenStructType;
import me.kuwg.re.type.struct.StructType;

import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import java.util.stream.Collectors;

public final class RGenStruct extends RDefaultStruct {
    private final Map<List<TypeRef>, RStruct> cache = new HashMap<>();
    private final List<ImplTemplate> impls = new ArrayList<>();

    public RGenStruct(final String fileName, final List<String> inherited, TypeRef type, List<RStructField> fields) {
        super(fileName, false, inherited, type, fields);
    }

    @Override
    public GenStructType type() {
        return (GenStructType) super.type();
    }

    public RStruct instantiate(List<TypeRef> rawTypes, CompilationContext cctx, final int line) {
        if (rawTypes.size() != type().getGenericTypes().size()) {
            return new RGenStructInitError(
                    "Expected " + type().getGenericTypes().size() + " generic arguments, got " + rawTypes.size(),
                    fileName, line
            ).raise();
        }

        List<TypeRef> types = rawTypes.stream().map(t -> ASTNode.evalType(t, cctx, fileName, line)).collect(Collectors.toList());

        if (cache.containsKey(types)) {
            return cache.get(types);
        }

        validateGenericConstraints(cctx, types, line);

        Map<String, TypeRef> mapping = new HashMap<>();
        for (int i = 0; i < type().getGenericTypes().size(); i++) {
            mapping.put(type().getGenericTypes().get(i).name(), types.get(i));
        }

        List<RStructField> newFields = new ArrayList<>();
        for (RStructField field : fields) {
            TypeRef replaced = ASTNode.replaceGenericType(field.type(), mapping, cctx, line);
            newFields.add(new RStructField(field.name(), field.mutable(), replaced));
        }

        String mangledName = mangleName(types);

        TypeRef newType = new StructType(mangledName, newFields.stream().map(RStructField::type).toList());

        RStruct specialized = new RStruct(fileName, false, inherited, newType, newFields);

        cache.put(List.copyOf(types), specialized);
        cctx.addStruct(false, mangledName, inherited, newType, newFields);

        declareStructIfNeeded(cctx, specialized);
        String ns = cctx.popNamespace();
        applyImpls(specialized, mapping, cctx, line);
        if (ns != null) cctx.pushNamespace(ns);

        return specialized;
    }

    private void declareStructIfNeeded(CompilationContext cctx, RStruct struct) {
        String name = struct.type().getLLVMName();

        if (cctx.isStructDeclared(name)) return;

        cctx.markStructDeclared(name);

        StringBuilder sb = new StringBuilder();
        sb.append(name).append(" = type { ");

        List<String> fieldTypes = struct.fields().stream().map(f -> ASTNode.evalType(f.type(), cctx, fileName, -1).getLLVMName()).toList();

        sb.append(String.join(", ", fieldTypes));
        sb.append(" }");

        cctx.addIR(sb.toString());
    }

    private String mangleName(List<TypeRef> types) {
        StringBuilder sb = new StringBuilder();
        sb.append(type().getName());
        sb.append("$");

        for (TypeRef t : types) {
            sb.append(encodeType(t));
        }

        return sb.toString();
    }

    public static String encodeType(TypeRef type) {
        String name = sanitize(type.getName());

        String base = name.length() + name;

        if (type instanceof GenStructType gen) {
            StringBuilder sb = new StringBuilder();
            sb.append("G");
            sb.append(base);

            for (TypeRef inner : gen.getFieldTypes()) {
                sb.append(encodeType(inner));
            }

            return sb.toString();
        }

        return base;
    }

    private void applyImpls(RStruct struct, Map<String, TypeRef> mapping, CompilationContext cctx, int line) {
        for (ImplTemplate impl : impls) {
            Map<String, TypeRef> combined = new HashMap<>(mapping);
            for (TypeParameter gen : impl.generics) {
                if (!combined.containsKey(gen.name())) {
                    new RGenStructInitError("Unresolved impl generic: " + gen.name(), fileName, line).raise();
                    return;
                }
            }

            for (RConstructor ctor : impl.constructors) {
                ctor = ctor.clone();

                List<FunctionParameter> substitutedParams = substituteParams(ctor.parameters(), combined, cctx, line);

                String mangledName = StructImplNode.generateName(struct.type().getName(), ctor.llvmName());

                List<FunctionParameter> withSelf = new ArrayList<>();
                withSelf.add(new FunctionParameter("self", false, new PointerType(struct.type())));
                withSelf.addAll(substitutedParams);

                FunctionDeclarationNode fn = new FunctionDeclarationNode(fileName, ctor.block().getNodes().get(0).getLine(), false, mangledName, withSelf, BuiltinTypes.NONE.getType(), ctor.block().clone());

                fn.replaceGenerics(combined, cctx);
                cctx.compilingConstructor = true;
                fn.compile(cctx);
                cctx.compilingConstructor = false;

                RFunction compiled = cctx.getFunction(mangledName, extractTypes(withSelf));
                struct.constructors().add(compiled);
            }

            for (ASTNode fnNode : impl.functions) {
                fnNode = fnNode.clone();

                RFunction compiled;

                if (fnNode instanceof FunctionDeclarationNode dec) {

                    List<FunctionParameter> params = substituteParams(dec.getParameters(), combined, cctx, line);

                    List<FunctionParameter> withSelf = new ArrayList<>();
                    withSelf.add(new FunctionParameter("self", false, new PointerType(struct.type())));
                    withSelf.addAll(params);

                    TypeRef original = dec.getReturnType();
                    TypeRef returnType = ASTNode.replaceGenericType(original, combined, cctx, line);

                    String mangledName = StructImplNode.generateName(struct.type().getName(), dec.getName());

                    FunctionDeclarationNode renamed = new FunctionDeclarationNode(fileName, dec.getLine(), false, mangledName, withSelf, returnType, dec.getBlock().clone());

                    renamed.replaceGenerics(combined, cctx);
                    renamed.compile(cctx);

                    compiled = cctx.getFunction(mangledName, extractTypes(withSelf));

                } else if (fnNode instanceof BuiltinFunctionDeclarationNode blt) {

                    List<FunctionParameter> params = substituteParams(blt.getParameters(), combined, cctx, line);

                    List<FunctionParameter> withSelf = new ArrayList<>();
                    withSelf.add(new FunctionParameter("self", false, new PointerType(struct.type())));
                    withSelf.addAll(params);

                    TypeRef original = blt.getReturnType();
                    TypeRef returnType = ASTNode.replaceGenericType(original, combined, cctx, line);

                    String mangledName = StructImplNode.generateName(struct.type().getName(), blt.getName());

                    BuiltinFunctionDeclarationNode renamed = new BuiltinFunctionDeclarationNode(
                            fileName, blt.getLine(), true, mangledName, withSelf, returnType, blt.isInline(), blt.getLlvmBody()
                    );

                    renamed.replaceGenerics(combined, cctx);
                    renamed.compile(cctx);

                    compiled = cctx.getFunction(mangledName, extractTypes(withSelf));
                } else {
                    throw new RInternalError("Invalid function node in impl");
                }

                struct.functions().add(compiled);
            }

            if (impl.destructor != null) {
                List<FunctionParameter> dtorParams = new ArrayList<>();
                dtorParams.add(new FunctionParameter("self", false, new PointerType(struct.type())));
                String dtorName = "\"" + struct.type().getName() + ":destructor\"";

                BlockNode dtorBlock = impl.destructor.clone();
                FunctionDeclarationNode dtor = new FunctionDeclarationNode(fileName, line, false, dtorName, dtorParams, BuiltinTypes.NONE.getType(), dtorBlock);

                dtor.replaceGenerics(combined, cctx);
                dtor.compile(cctx);

                RFunction compiledDtor = cctx.getFunction(dtorName, extractTypes(dtorParams));
                if (compiledDtor != null) {
                    struct.setDestructor(compiledDtor);
                    RDefaultStruct registered = cctx.getStruct(struct.type().getName());
                    if (registered != null && registered != struct) registered.setDestructor(compiledDtor);
                }
            }
        }
    }

    private List<FunctionParameter> substituteParams(List<FunctionParameter> params, Map<String, TypeRef> mapping, final CompilationContext cctx, int line) {
        List<FunctionParameter> result = new ArrayList<>();

        for (FunctionParameter p : params) {
            result.add(new FunctionParameter(p.name(), p.mutable(), ASTNode.replaceGenericType(p.type(), mapping, cctx, line)));
        }

        return result;
    }

    private List<TypeRef> extractTypes(List<FunctionParameter> params) {
        return params.stream().map(FunctionParameter::type).toList();
    }

    public static String sanitize(String s) {
        return s.replaceAll("[^A-Za-z0-9_]", "_");
    }

    public void addImplTemplate(List<TypeParameter> generics, List<RConstructor> constructors, List<ASTNode> functions, BlockNode destructor) {
        impls.add(new ImplTemplate(generics, constructors, functions, destructor));
    }

    private void validateGenericConstraints(CompilationContext cctx, List<TypeRef> actualTypes, int line) {
        List<TypeParameter> params = type().getGenericTypes();

        for (int i = 0; i < params.size(); i++) {
            TypeParameter tp = params.get(i);
            if (tp.inherited() == null) continue;

            TypeRef actual = actualTypes.get(i);

            if (!satisfiesConstraint(cctx, actual.getName(), tp.inherited())) {
                new RGenStructInitError(
                        "Type '" + actual.getName() + "' does not satisfy constraint '" + tp.inherited() +
                                "' for generic '" + tp.name() + "'",
                        fileName, line
                ).raise();
            }
        }
    }

    private boolean satisfiesConstraint(CompilationContext cctx, String actual, String required) {
        if (actual.equals(required)) {
            return true;
        }

        RDefaultStruct struct = cctx.getStruct(actual);
        if (struct == null) {
            return false;
        }

        return inherits(cctx, struct, required);
    }

    private boolean inherits(CompilationContext cctx, RDefaultStruct struct, String required) {
        for (String parent : struct.inherited()) {
            if (parent.equals(required)) {
                return true;
            }

            RDefaultStruct inheritedStruct = cctx.getStruct(parent);
            if (inheritedStruct != null && inherits(cctx, inheritedStruct, required)) {
                return true;
            }
        }

        return false;
    }

    private record ImplTemplate(List<TypeParameter> generics, List<RConstructor> constructors,
                                List<ASTNode> functions, BlockNode destructor) {
    }
}