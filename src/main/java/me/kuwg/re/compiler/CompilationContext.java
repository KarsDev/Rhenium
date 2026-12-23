package me.kuwg.re.compiler;

import me.kuwg.re.ast.nodes.statement.TryCatchNode;
import me.kuwg.re.ast.nodes.variable.VariableReference;
import me.kuwg.re.ast.types.value.PointerValueNode;
import me.kuwg.re.ast.types.value.ValueNode;
import me.kuwg.re.compiler.capture.CaptureFrame;
import me.kuwg.re.compiler.enums.REnum;
import me.kuwg.re.compiler.error.CatchScopeStack;
import me.kuwg.re.compiler.function.RFunction;
import me.kuwg.re.compiler.label.LabelContext;
import me.kuwg.re.compiler.loop.LoopContext;
import me.kuwg.re.compiler.struct.RDefaultStruct;
import me.kuwg.re.compiler.struct.RGenStruct;
import me.kuwg.re.compiler.struct.RPendingDestructor;
import me.kuwg.re.compiler.struct.RStruct;
import me.kuwg.re.compiler.trait.Trait;
import me.kuwg.re.compiler.trait.TraitRef;
import me.kuwg.re.compiler.variable.RStructField;
import me.kuwg.re.compiler.variable.RVariable;
import me.kuwg.re.copy.CopyFunctionGenerator;
import me.kuwg.re.env.OperatingSystem;
import me.kuwg.re.error.errors.RInternalError;
import me.kuwg.re.error.errors.function.RMainFunctionError;
import me.kuwg.re.error.errors.parser.RParserError;
import me.kuwg.re.module.ModuleLoadingHelper;
import me.kuwg.re.type.TypeRef;
import me.kuwg.re.type.builtin.BuiltinTypes;
import me.kuwg.re.type.iterable.arr.ArrayType;
import me.kuwg.re.type.ptr.PointerType;
import me.kuwg.re.type.struct.AppliedGenStructType;
import me.kuwg.re.type.struct.GenStructType;
import me.kuwg.re.type.struct.StructType;

import java.io.File;
import java.io.FileWriter;
import java.io.IOException;
import java.nio.file.Path;
import java.util.*;

import static me.kuwg.re.writer.Writeable.TAB;

public final class CompilationContext {
    private static final boolean DEBUG = false;
    private static final String ERROR_LINE = "";
    public final boolean writeExceptionLines;
    private final String fileName;
    private final Map<String, TypeRef> typeMap;
    private final ModuleLoadingHelper loader;
    private final List<String> irCode = new ArrayList<>();
    private final StringBuilder declarations = new StringBuilder();
    private final StringBuilder globalCode = new StringBuilder();
    private final Deque<StringBuilder> codeStack = new ArrayDeque<>();
    private final Map<String, RVariable> variables = new HashMap<>();
    private final RFunctions functions = new RFunctions();
    private final Stack<LoopContext> loopStack = new Stack<>();
    private final Map<String, RDefaultStruct> structs = new HashMap<>();
    private final CatchScopeStack catchScopeStack = new CatchScopeStack();
    private final Map<String, Path> nativeCPPModules = new LinkedHashMap<>();
    private final Set<String> declaredIR = new LinkedHashSet<>();
    private final Set<String> declaredStructs = new LinkedHashSet<>();
    private final Set<String> declaredGlobals = new HashSet<>();
    private final Deque<String> namespaceStack = new ArrayDeque<>();
    private final Map<String, REnum> enums = new HashMap<>();
    private final Map<String, Trait> traits = new HashMap<>();
    private final Map<String, List<TraitRef>> structTraits = new HashMap<>();
    private final Deque<List<RPendingDestructor>> destructorScopes = new ArrayDeque<>();
    private final CopyFunctionGenerator copy = new CopyFunctionGenerator(this);
    private final Deque<LabelContext> labelStack = new ArrayDeque<>();
    private final Deque<String> savedLabels = new ArrayDeque<>();
    private final Deque<StringBuilder> functionAllocas = new ArrayDeque<>();
    private final Deque<CaptureFrame> captureStack = new ArrayDeque<>();
    public boolean compilingConstructor = false;
    private Stack<Map<String, RVariable>> scopeStack = new Stack<>();
    private String currentLabel = "entry";
    private int registerCounter = 1;
    private int indentLevel = 1;
    private int labelCounter = 0;
    private int allocaCounter = 0;

    public CompilationContext(final String fileName, Map<String, TypeRef> typeMap, final ModuleLoadingHelper loader, final boolean writeExceptionLines) {
        this.fileName = fileName;
        this.typeMap = typeMap;
        this.loader = loader;
        this.writeExceptionLines = writeExceptionLines;

        irCode.add("; Generated LLVM IR\n\n");
        codeStack.push(globalCode);
    }

    public void pushFunctionBody() {
        codeStack.push(new StringBuilder());
        functionAllocas.push(new StringBuilder());

        savedLabels.push(currentLabel);
        currentLabel = "entry";
    }

    public String popFunctionBody() {
        String body = codeStack.pop().toString();
        String allocas = functionAllocas.pop().toString();

        currentLabel = savedLabels.isEmpty() ? "entry" : savedLabels.pop();

        if (!allocas.isEmpty()) {
            body = insertEntryAllocas(body, allocas);
        }

        return body;
    }

    public void emitAlloca(String instruction) {
        if (functionAllocas.isEmpty()) {
            throw new RInternalError(
                    "Cannot emit alloca outside a function body"
            );
        }

        String line = instruction.strip();

        if (!line.matches("^%.*\\s*=\\s*alloca\\b.*$")) {
            throw new RInternalError(
                    "Invalid alloca instruction: " + line
            );
        }

        functionAllocas.peek()
                .append(TAB)
                .append(line)
                .append('\n');
    }

    private String insertEntryAllocas(String body, String allocas) {
        int lineStart = 0;

        while (lineStart < body.length()) {
            int lineEnd = body.indexOf('\n', lineStart);

            if (lineEnd < 0) {
                lineEnd = body.length();
            }

            String line = body.substring(lineStart, lineEnd).strip();

            if (line.startsWith("entry:")) {
                int insertionPoint =
                        lineEnd < body.length() ? lineEnd + 1 : lineEnd;

                return body.substring(0, insertionPoint)
                        + allocas
                        + body.substring(insertionPoint);
            }

            lineStart = lineEnd + 1;
        }

        return allocas + body;
    }

    public String nextAllocaName(String hint) {
        String safeHint = hint.replaceAll("[^A-Za-z0-9_.$]", "_");

        return "%__alloca_" + safeHint + "_" + allocaCounter++;
    }

    public String nextRegister() {
        return "%" + registerCounter++;
    }

    public @SuppressWarnings("unused") void emit(String s) {
        if (DEBUG && s.contains(ERROR_LINE)) throw new RInternalError();
        if (s.contains(" ptr*")) {
            System.err.println("WARNING: emitted invalid LLVM opaque pointer syntax:");
            System.err.println(s);

            s = s.replace("ptr*", "ptr");
        }
        if (s.strip().matches("^[A-Za-z_][A-Za-z0-9_]*_[0-9]+:$")) registerCounter++;
        final String stripped = s.strip();
        if (stripped.matches("^[A-Za-z_][A-Za-z0-9_.$]*:$")) {
            currentLabel = stripped.substring(0, stripped.length() - 1);
        }
        if (stripped.matches("^[A-Za-z_][A-Za-z0-9_]*_[0-9]+:$")) registerCounter++;

        Objects.requireNonNull(codeStack.peek()).append(TAB.repeat(indentLevel)).append(s).append('\n');
    }

    public void pushIndent() {
        indentLevel++;
    }

    public void popIndent() {
        if (indentLevel > 0) indentLevel--;
    }

    public boolean emptyScope() {
        return scopeStack.isEmpty();
    }

    public void pushScope() {
        scopeStack.push(new HashMap<>());
    }

    public void popScope() {
        if (!scopeStack.isEmpty()) scopeStack.pop();
    }

    public void addVariable(RVariable v) {
        if (!scopeStack.isEmpty()) {
            scopeStack.peek().put(v.name(), v);
        } else {
            new RParserError("Variable outside of a scope", fileName, -1);
        }
    }

    public void addGlobal(RVariable v) {
        variables.put(v.name(), v);
    }

    public RVariable getVariable(String name) {
        for (int i = scopeStack.size() - 1; i >= 0; i--) {
            var v = scopeStack.get(i).get(name);
            if (v != null) return v;
        }

        CaptureFrame frame = captureStack.peek();
        if (frame != null && frame.inner == scopeStack) {
            var captured = frame.resolve(name);
            if (captured != null) return captured;
        }

        var direct = variables.get(name);
        if (direct != null) return direct;

        if (name.contains("$$")) return null;

        String ns = currentNamespace();
        while (true) {
            String candidate = ns.isEmpty() ? name : ns + "$$" + name;
            RVariable v = variables.get(candidate);
            if (v != null) return v;

            int idx = ns.lastIndexOf("::");
            if (idx < 0) break;
            ns = ns.substring(0, idx);
        }

        return null;
    }

    public Stack<Map<String, RVariable>> detachScopes() {
        Stack<Map<String, RVariable>> old = scopeStack;
        scopeStack = new Stack<>();
        return old;
    }

    public void restoreScopes(Stack<Map<String, RVariable>> old) {
        scopeStack = old;
    }

    public List<String> detachNamespaces() {
        List<String> old = new ArrayList<>(namespaceStack);
        namespaceStack.clear();
        return old;
    }

    public void restoreNamespaces(List<String> old) {
        namespaceStack.clear();
        namespaceStack.addAll(old);
    }

    public CaptureFrame pushCaptureFrame(Stack<Map<String, RVariable>> outer) {
        CaptureFrame frame = new CaptureFrame(captureStack.peek(), outer, scopeStack);
        captureStack.push(frame);
        return frame;
    }

    public void popCaptureFrame() {
        captureStack.pop();
    }

    public void discardDestructorScope() {
        destructorScopes.pop();
    }

    public void addFunction(RFunction f) {
        functions.add(f);
    }

    public RFunction getFunction(String name, List<TypeRef> parameters) {
        return functions.get(name, parameters);
    }

    public @SuppressWarnings("unused") void writeAllFunctions() {
        functions.writeAll();
    }

    public RFunction getExact(String name, List<TypeRef> parameters) {
        return functions.getExact(name, parameters);
    }

    public void addStruct(boolean builtin, String name, final List<String> inherited, TypeRef type, List<RStructField> fields) {
        if (type instanceof GenStructType) {
            structs.put(name, new RGenStruct(fileName, inherited, type, fields));
        } else {
            structs.put(name, new RStruct(fileName, builtin, inherited, type, fields));
        }
    }

    public void addStruct(String name, RDefaultStruct struct) {
        structs.put(name, struct);
    }

    public RDefaultStruct getStruct(String name) {
        return structs.get(name);
    }

    public void pushTryCatchScope(final List<TryCatchNode.CompiledCatch> compiledCatches) {
        catchScopeStack.pushCatchScope(compiledCatches);
    }

    public List<TryCatchNode.CompiledCatch> popTryCatchScope() {
        return catchScopeStack.popCatchScope();
    }

    public void addNativeCPPModule(String id, Path path) {
        nativeCPPModules.putIfAbsent(id, path);
    }

    public boolean declareOnce(String name) {
        return declaredGlobals.add(name);
    }

    public @SuppressWarnings("unused") void addIR(String ir) {
        if (DEBUG && ir.contains(ERROR_LINE)) throw new RInternalError();

        String[] lines = ir.split("\n");
        for (String line : lines) {
            String trimmed = line.split(";")[0].strip();
            if (trimmed.isEmpty()) continue;

            if (!declaredIR.contains(trimmed)) {
                irCode.add(line);
                declaredIR.add(trimmed);
            }
        }
    }

    public @SuppressWarnings("unused") void declare(String declaration) {
        if (DEBUG && declaration.contains(ERROR_LINE)) throw new RInternalError();
        declarations.append(declaration).append('\n');
    }

    public void include(int line, String sourceFile, String name, String pkg) {
        loader.loadModule(fileName, line, typeMap, sourceFile, name, pkg, this);
    }

    public Stack<LoopContext> getLoopStack() {
        return loopStack;
    }

    public String nextLabel(String prefix) {
        return prefix + "_" + (labelCounter++);
    }

    public void addTypes(Map<String, TypeRef> typeMap) {
        this.typeMap.putAll(typeMap);
    }

    public boolean isStructDeclared(String struct) {
        return declaredStructs.contains(struct);
    }

    public void markStructDeclared(String struct) {
        declaredStructs.add(struct);
    }

    public String ensureValue(final ValueNode node, final String reg) {
        final TypeRef currentType = node.getType();
        if (currentType instanceof StructType) {
            if (node instanceof VariableReference vr) {
                var var = vr.getVariable(this);
                if (var != null && reg.equals(var.addrReg())) {
                    String loaded = nextRegister();
                    String llvmType = currentType.getLLVMName();

                    emit(loaded + " = load " + llvmType + ", " + llvmType + "* " + reg);
                    return loaded;
                }
            }

            return reg;
        }

        if (currentType instanceof ArrayType arrType && arrType.isStatic()) {
            String llvmArrayType = arrType.getLLVMName();

            TypeRef base = arrType.getInner();
            int depth = 1;
            while (base instanceof ArrayType inner && inner.isStatic()) {
                base = inner.getInner();
                depth++;
            }

            String arrayPtr;
            if (node instanceof PointerValueNode) {
                arrayPtr = reg;
            } else {
                String raw = nextRegister();
                emit(raw + " = call i8* @malloc(i64 " + arrType.getSize() + ")");

                arrayPtr = nextRegister();
                emit(arrayPtr + " = bitcast i8* " + raw + " to " + llvmArrayType + "*");
                emit("store " + llvmArrayType + " " + reg + ", " + llvmArrayType + "* " + arrayPtr);
            }

            final String indices = "i64 0" + ", i64 0".repeat(Math.max(0, depth));

            String dataPtr = nextRegister();
            emit(dataPtr + " = getelementptr " + llvmArrayType + ", " + llvmArrayType + "* " + arrayPtr + ", " + indices);

            return dataPtr;
        }

        return reg;
    }

    public void pushNamespace(String ns) {
        namespaceStack.push(ns);
    }

    public String popNamespace() {
        if (!namespaceStack.isEmpty()) return namespaceStack.pop();
        return null;
    }

    public String currentNamespace() {
        if (namespaceStack.isEmpty()) return "";
        var it = namespaceStack.descendingIterator();
        StringBuilder sb = new StringBuilder();
        while (it.hasNext()) {
            if (!sb.isEmpty()) sb.append("::");
            sb.append(it.next());
        }
        return sb.toString();
    }

    public String qualify(String name) {
        String ns = currentNamespace();
        return ns.isEmpty() ? name : ns + "$$" + name;
    }

    public void pushDestructorScope() {
        destructorScopes.push(new ArrayList<>());
    }

    public void registerDestructor(String addrReg, RFunction destructor) {
        if (destructorScopes.isEmpty()) {
            return;
        }

        destructorScopes.peek().add(new RPendingDestructor(addrReg, destructor));
    }

    public void unregisterDestructor(String addrReg) {
        for (List<RPendingDestructor> scope : destructorScopes) {
            scope.removeIf(d -> d.addrReg().equals(addrReg));
        }
    }

    public void popDestructorScope() {
        List<RPendingDestructor> dtors = destructorScopes.pop();

        for (int i = dtors.size() - 1; i >= 0; i--) {
            RPendingDestructor d = dtors.get(i);

            emit("call void @" + d.destructor().llvmName() + "(ptr " + d.addrReg() + ")");
        }
    }

    public void pushLabel(LabelContext context) {
        labelStack.push(context);
    }

    public void popLabel() {
        labelStack.pop();
    }

    public LabelContext getLabel(String name) {
        return labelStack.stream().filter(context -> context.name().equals(name)).findFirst().orElse(null);
    }

    public String currentLabel() {
        return currentLabel;
    }

    public void compile(File llvmFile, File executableFile, List<String> clangArgs, boolean keepLLVM) throws IOException {
        var main = getFunction("main", List.of());
        if (main == null) {
            main = getFunction("main", List.of(new ArrayType(ArrayType.UNKNOWN_SIZE, BuiltinTypes.STR.getType()), BuiltinTypes.INT.getType()));
        }

        if (main == null) {
            noMain(llvmFile);
        } else {
            withMain(main, llvmFile);
        }

        runCompilationCommand(llvmFile.getAbsolutePath(), executableFile.getAbsolutePath(), clangArgs, keepLLVM);
    }

    private void noMain(File output) throws IOException {
        StringBuilder finalOutput = new StringBuilder();

        finalOutput.append("\n; IR DECLARATIONS\n");
        for (final String s : irCode) {
            finalOutput.append(s).append("\n");
        }

        finalOutput.append("\n; DECLARATIONS\n");
        finalOutput.append(declarations);

        finalOutput.append("\ndefine i32 @main() {\n");
        finalOutput.append("entry:\n");
        finalOutput.append(globalCode);
        finalOutput.append(TAB + "ret i32 0\n}\n\n; End of module\n");

        try (FileWriter writer = new FileWriter(output)) {
            writer.write(finalOutput.toString());
        }
    }

    private void withMain(RFunction main, File output) throws IOException {
        if (!main.returnType().equals(BuiltinTypes.INT.getType())) {
            throw new RInternalError("internal error: main function should return int");
        }

        if (!globalCode.isEmpty() && containsInvalidGlobalCode(globalCode.toString())) {
            new RMainFunctionError("You cannot declare code if you declared the main function", fileName, -1).raise();
            return;
        }

        StringBuilder finalOutput = new StringBuilder();

        finalOutput.append("\n; IR DECLARATIONS\n");
        for (final String s : irCode) {
            finalOutput.append(s).append("\n");
        }

        finalOutput.append("\n; DECLARATIONS\n");
        finalOutput.append(declarations);

        finalOutput.append(globalCode);

        finalOutput.append("; End of module\n");

        try (FileWriter writer = new FileWriter(output)) {
            writer.write(finalOutput.toString());
        }
    }

    private boolean containsInvalidGlobalCode(String code) {
        return Arrays.stream(code.split("\n")).map(String::trim).filter(line -> !line.isEmpty()).filter(line -> !line.startsWith(";")).anyMatch(line -> {
            String[] parts = line.split("\\s+");
            return parts.length == 0 || !parts[0].contains("_global_load");
        });
    }

    public void addEnum(String name, REnum rEnum) {
        enums.put(name, rEnum);
    }

    public REnum getEnum(String name) {
        return enums.get(name);
    }

    public boolean isEnumDeclared(String name) {
        return enums.containsKey(name);
    }

    public void setStructTraits(String struct, List<TraitRef> refs) {
        structTraits.put(struct, refs);
    }

    public List<TraitRef> getStructTraits(String struct) {
        return structTraits.getOrDefault(struct, List.of());
    }

    public void addTrait(String name, Trait trait) {
        traits.put(name, trait);
    }

    public Trait getTrait(String name) {
        return traits.get(name);
    }

    public boolean isTraitDeclared(String name) {
        return traits.containsKey(name);
    }

    public void ensureCopyFunction(TypeRef type, String fileName, int line) {
        copy.ensure(type, fileName, line);
    }

    private void runCommand(List<String> command) throws IOException {
        ProcessBuilder builder = new ProcessBuilder(command);
        builder.inheritIO();

        Process process = builder.start();

        try {
            int exitCode = process.waitFor();

            if (exitCode != 0) {
                throw new IOException(
                        "Command failed with exit code " + exitCode
                                + ": " + String.join(" ", command)
                );
            }
        } catch (InterruptedException e) {
            Thread.currentThread().interrupt();
            throw new IOException("Compilation interrupted", e);
        }
    }

    private void runCompilationCommand(
            String llvmFile,
            String executableFile,
            List<String> clangArgs,
            boolean keepLLVM
    ) throws IOException {

        Path executable = Path.of(executableFile).toAbsolutePath();
        Path llvm = Path.of(llvmFile).toAbsolutePath();

        String tempBase = executable.toString();

        int lastDot = tempBase.lastIndexOf('.');
        if (lastDot > 0) {
            tempBase = tempBase.substring(0, lastDot);
        }

        Path combined = Path.of(tempBase + ".combined.ll");
        Path optimized = Path.of(tempBase + ".opt.bc");

        List<Path> llFiles = new ArrayList<>();
        List<Path> temporaryFiles = new ArrayList<>();

        List<String> commonFlags = new ArrayList<>(List.of(
                "-O3",
                "-flto",
                "-std=c++17"
        ));

        if (clangArgs != null) {
            commonFlags.addAll(clangArgs);
        }

        for (Path source : nativeCPPModules.values()) {
            Path src = source.toAbsolutePath();
            Path ll = Path.of(src + ".ll");

            List<String> command = new ArrayList<>();
            command.add("clang++");
            command.addAll(commonFlags);

            command.add("-S");
            command.add("-emit-llvm");
            command.add(src.toString());
            command.add("-o");
            command.add(ll.toString());

            runCommand(command);

            llFiles.add(ll);
        }

        boolean hasNativeModules = !llFiles.isEmpty();

        if (hasNativeModules) {
            List<String> command = new ArrayList<>();

            command.add("llvm-link");
            command.add(llvm.toString());

            for (Path ll : llFiles) {
                command.add(ll.toString());
            }

            command.add("-S");
            command.add("-o");
            command.add(combined.toString());

            runCommand(command);
        }

        Path linked = hasNativeModules ? combined : llvm;

        runCommand(List.of(
                "opt",
                "-passes=default<O3>,globaldce",
                linked.toString(),
                "-o",
                optimized.toString()
        ));

        List<String> command = new ArrayList<>();

        command.add("clang++");

        command.addAll(List.of(
                "-O3",
                "-funroll-loops",
                "-fomit-frame-pointer",
                "-flto"
        ));

        command.add("-march=native");
        command.add("-mtune=native");

        switch (OperatingSystem.current()) {
            case WINDOWS -> {
                command.add("-fuse-ld=lld");

                command.addAll(List.of(
                        "-lws2_32",
                        "-lgdi32",
                        "-luser32",
                        "-lgdiplus"
                ));
            }

            case LINUX, MACOS -> command.add("-fuse-ld=lld");

            default -> throw new IOException(
                    "Unsupported operating system: "
                            + System.getProperty("os.name")
            );
        }

        if (clangArgs != null) {
            command.addAll(clangArgs);
        }

        command.add(optimized.toString());
        command.add("-o");
        command.add(executable.toString());

        runCommand(command);

        temporaryFiles.add(optimized);

        if (hasNativeModules) {
            temporaryFiles.addAll(llFiles);

            if (!keepLLVM) {
                temporaryFiles.add(combined);
                temporaryFiles.add(llvm);
            }
        } else if (!keepLLVM) {
            temporaryFiles.add(llvm);
        }

        for (Path temporary : temporaryFiles) {
            java.nio.file.Files.deleteIfExists(temporary);
        }
    }

    public TypeRef resolveConcrete(TypeRef t, final int line) {
        if (t instanceof AppliedGenStructType a) {
            List<TypeRef> args = a.args().stream().map(t1 -> resolveConcrete(t1, line)).toList();
            RGenStruct gen = (RGenStruct) getStruct(a.base().getName());
            return gen.instantiate(args, this, line).type();
        }
        if (t instanceof PointerType p) return new PointerType(resolveConcrete(p.getInner(), line));
        if (t instanceof ArrayType a) return new ArrayType(a.size(), resolveConcrete(a.getInner(), line));
        return t;
    }
}
