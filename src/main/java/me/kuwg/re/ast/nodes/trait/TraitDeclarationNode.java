package me.kuwg.re.ast.nodes.trait;

import me.kuwg.re.ast.ASTNode;
import me.kuwg.re.ast.nodes.function.declaration.FunctionParameter;
import me.kuwg.re.ast.types.global.GlobalNode;
import me.kuwg.re.ast.types.load.TopLevelNode;
import me.kuwg.re.compiler.CompilationContext;
import me.kuwg.re.compiler.trait.Trait;
import me.kuwg.re.compiler.trait.TraitChecker;
import me.kuwg.re.compiler.trait.TraitFunction;
import me.kuwg.re.compiler.trait.TraitRef;
import me.kuwg.re.error.errors.trait.RInheritanceError;
import me.kuwg.re.error.errors.trait.RTraitAlreadyDeclaredError;
import me.kuwg.re.type.TypeRef;

import java.util.HashMap;
import java.util.List;
import java.util.Map;

public class TraitDeclarationNode extends ASTNode implements GlobalNode, TopLevelNode {
    private boolean loaded;

    private final String name;
    private final List<String> typeParameters;
    private final List<TraitRef> inheritedTraits;
    private final Map<String, TraitFunction> functions;

    public TraitDeclarationNode(final String fileName, final int line, final String name, final List<String> typeParameters, final List<TraitRef> inheritedTraits, final Map<String, TraitFunction> functions) {
        super(fileName, line);
        this.name = name;
        this.typeParameters = typeParameters;
        this.inheritedTraits = inheritedTraits;
        this.functions = functions;
    }

    @Override
    public ASTNode clone() {
        return this;
    }

    @Override
    public void replaceGenerics(final Map<String, TypeRef> generics, final CompilationContext cctx) {
        final Map<String, TypeRef> outer = new HashMap<>(generics);
        typeParameters.forEach(outer::remove);

        for (final TraitFunction function : functions.values()) {
            function.params().forEach(p -> p.setType(TraitChecker.substitute(p.type(), outer, (t, g) -> replaceGenericType(t, g, cctx))));
            function.setReturnType(TraitChecker.substitute(function.getReturnType(), outer, (t, g) -> replaceGenericType(t, g, cctx)));
        }
    }

    @Override
    public void compile(final CompilationContext cctx) {
        cctx.declare("; Trait declaration: " + name);
        if (!loaded) load(cctx);
    }

    @Override
    public void write(final StringBuilder sb, final String indent) {
        sb.append(indent).append("Trait Declaration").append(NEWLINE)
                .append(indent).append(TAB).append("Name: ").append(name).append(NEWLINE)
                .append(indent).append(TAB).append("Functions:").append(NEWLINE);
        functions.values().forEach(f -> f.write(sb, indent + TAB + TAB));
    }

    @Override
    public void load(final CompilationContext cctx) {
        if (loaded) return;

        if (cctx.isTraitDeclared(name)) {
            new RTraitAlreadyDeclaredError(name, line, fileName).raise();
            return;
        }

        Map<String, TraitFunction> allFunctions = new HashMap<>(functions);

        for (final TraitRef ref : inheritedTraits) {
            Trait trait = cctx.getTrait(ref.name());
            if (trait == null) {
                new RInheritanceError("Trait not found: " + ref.name(), fileName, line).raise();
                return;
            }

            if (trait.typeParameters().size() != ref.args().size()) {
                new RInheritanceError("Trait '" + ref.name() + "' expects " + trait.typeParameters().size() + " type arguments but got " + ref.args().size(), fileName, line).raise();
                return;
            }

            final Map<String, TypeRef> bindings = trait.bind(ref.args());
            trait.functions().forEach((fname, f) -> allFunctions.put(fname, specialize(f, bindings, cctx)));
        }

        cctx.addTrait(
                name,
                new Trait(name, typeParameters, allFunctions)
        );

        loaded = true;
    }

    private TraitFunction specialize(final TraitFunction function, final Map<String, TypeRef> bindings, final CompilationContext cctx) {
        if (bindings.isEmpty()) return function;

        List<FunctionParameter> params = function.params().stream()
                .map(p -> new FunctionParameter(p.name(), p.mutable(), TraitChecker.substitute(p.type(), bindings, (t, g) -> replaceGenericType(t, g, cctx))))
                .toList();

        return new TraitFunction(function.getName(), params, TraitChecker.substitute(function.getReturnType(), bindings, (t, g) -> replaceGenericType(t, g, cctx)));
    }
}
