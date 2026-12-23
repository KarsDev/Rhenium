package me.kuwg.re.compiler.trait;

import me.kuwg.re.compiler.CompilationContext;
import me.kuwg.re.compiler.function.RFunction;
import me.kuwg.re.compiler.generic.TypeParameter;
import me.kuwg.re.compiler.struct.RDefaultStruct;
import me.kuwg.re.error.errors.trait.RInheritanceError;
import me.kuwg.re.type.TypeRef;
import me.kuwg.re.type.generic.GenericType;
import me.kuwg.re.type.struct.AppliedGenStructType;
import me.kuwg.re.type.struct.StructType;
import me.kuwg.re.type.trait.AppliedTraitType;
import me.kuwg.re.type.trait.TraitType;

import java.util.*;
import java.util.function.BiFunction;

public final class TraitChecker {
    private TraitChecker() {
    }

    public static void check(final CompilationContext cctx, final String structName, final RDefaultStruct struct, final Map<String, TypeRef> structBindings, final BiFunction<TypeRef, Map<String, TypeRef>, TypeRef> replace, final String fileName, final int line) {
        for (final TraitRef ref : cctx.getStructTraits(structName)) {
            Trait trait = cctx.getTrait(ref.name());

            if (trait == null) {
                new RInheritanceError("Could not find trait " + ref.name() + " while checking inheritance of struct " + structName, fileName, line).raise();
                return;
            }

            if (trait.typeParameters().size() != ref.args().size()) {
                new RInheritanceError("Trait '" + ref.name() + "' expects " + trait.typeParameters().size() + " type arguments but got " + ref.args().size(), fileName, line).raise();
                return;
            }

            List<TypeRef> args = ref.args().stream().map(a -> substitute(a, structBindings, replace)).toList();

            Map<String, TypeRef> traitBindings = trait.bind(args);

            trait.functions().forEach((name, expected) -> {
                boolean found = implementsFunction(cctx, struct, name, expected, traitBindings, structBindings, replace, new HashSet<>(), line);

                if (!found) {
                    new RInheritanceError("Struct '" + structName + "' does not implement trait function '" + name + "' from trait '" + trait.name() + "'", fileName, line).raise();
                }
            });
        }
    }

    public static TypeRef substitute(final TypeRef type, final Map<String, TypeRef> bindings, final BiFunction<TypeRef, Map<String, TypeRef>, TypeRef> replace) {
        if (type instanceof GenericType generic) {
            TypeRef resolved = bindings.get(generic.name());
            return resolved != null ? resolved : type;
        }

        if (type instanceof AppliedTraitType trait) {
            return new AppliedTraitType(trait.name(), trait.args().stream().map(a -> substitute(a, bindings, replace)).toList());
        }

        if (type instanceof AppliedGenStructType struct) {
            return new AppliedGenStructType(struct.base(), struct.args().stream().map(a -> substitute(a, bindings, replace)).toList());
        }

        return bindings.isEmpty() ? type : replace.apply(type, bindings);
    }

    private static boolean implementsFunction(final CompilationContext cctx, final RDefaultStruct struct, final String name, final TraitFunction expected, final Map<String, TypeRef> traitBindings, final Map<String, TypeRef> structBindings, final BiFunction<TypeRef, Map<String, TypeRef>, TypeRef> replace, final Set<String> visiting, final int line) {
        List<TypeRef> params = expected.params().stream().map(p -> cctx.resolveConcrete(substitute(p.type(), traitBindings, replace), line)).toList();

        TypeRef returnType = substitute(expected.getReturnType(), traitBindings, replace);

        return struct.functions().stream().anyMatch(f -> {
            if (!simpleName(f.name).equals(name) || f.parameters.size() - 1 != params.size()) {
                return false;
            }

            for (int i = 0; i < params.size(); i++) {
                TypeRef actualParam = cctx.resolveConcrete(substitute(f.parameters.get(i + 1).type(), structBindings, replace), line);

                if (!actualParam.isCompatibleWith(params.get(i))) {
                    return false;
                }
            }

            return returnMatches(cctx, f, returnType, structBindings, replace, visiting, line);
        });
    }

    private static boolean hasInheritedTrait(
            final CompilationContext cctx,
            final TypeRef rawActual,
            final TypeRef actual,
            final String expectedTrait,
            final List<TypeRef> expectedArgs,
            final Map<String, TypeRef> outerBindings,
            final BiFunction<TypeRef, Map<String, TypeRef>, TypeRef> replace,
            final int line
    ) {
        String structName;
        Map<String, TypeRef> bindings = new HashMap<>();

        if (rawActual instanceof AppliedGenStructType applied) {
            structName = applied.base().getName();

            List<TypeParameter> parameters = applied.base().getGenericTypes();

            if (parameters.size() != applied.args().size()) {
                return false;
            }

            for (int i = 0; i < parameters.size(); i++) {
                TypeRef arg = substitute(
                        applied.args().get(i),
                        outerBindings,
                        replace
                );

                bindings.put(
                        parameters.get(i).name(),
                        cctx.resolveConcrete(arg, line)
                );
            }
        } else if (actual instanceof StructType st) {
            structName = st.name();
        } else {
            return false;
        }

        return hasInheritedTraitRecursive(
                cctx,
                structName,
                bindings,
                expectedTrait,
                expectedArgs,
                replace,
                new HashSet<>(),
                line
        );
    }

    private static boolean hasInheritedTraitRecursive(
            final CompilationContext cctx,
            final String structName,
            final Map<String, TypeRef> bindings,
            final String expectedTrait,
            final List<TypeRef> expectedArgs,
            final BiFunction<TypeRef, Map<String, TypeRef>, TypeRef> replace,
            final Set<String> visiting,
            final int line
    ) {
        String key = structName + ":" + bindings;

        if (!visiting.add(key)) {
            return false;
        }

        for (TraitRef inherited : cctx.getStructTraits(structName)) {
            List<TypeRef> inheritedArgs = inherited.args()
                    .stream()
                    .map(a -> cctx.resolveConcrete(
                            substitute(a, bindings, replace), line
                    ))
                    .toList();

            if (inherited.name().equals(expectedTrait)
                    && inheritedArgs.size() == expectedArgs.size()) {

                boolean matches = true;

                for (int i = 0; i < inheritedArgs.size(); i++) {
                    TypeRef expected = cctx.resolveConcrete(
                            expectedArgs.get(i), line
                    );

                    if (!inheritedArgs.get(i).isCompatibleWith(expected)) {
                        matches = false;
                        break;
                    }
                }

                if (matches) {
                    visiting.remove(key);
                    return true;
                }
            }

        }

        visiting.remove(key);
        return false;
    }

    private static boolean returnMatches(final CompilationContext cctx, final RFunction f, final TypeRef expected, final Map<String, TypeRef> structBindings, final BiFunction<TypeRef, Map<String, TypeRef>, TypeRef> replace, final Set<String> visiting, final int line) {
        TypeRef rawActual = substitute(f.returnType, structBindings, replace);

        TypeRef actual = cctx.resolveConcrete(rawActual, line);

        final String traitName;
        final List<TypeRef> args;

        if (expected instanceof AppliedTraitType t) {
            traitName = t.name();
            args = t.args().stream().map(a -> cctx.resolveConcrete(a, line)).toList();
        } else if (expected instanceof TraitType t) {
            traitName = t.getName();
            args = List.of();
        } else {
            return actual.isCompatibleWith(cctx.resolveConcrete(expected, line));
        }

        if (hasInheritedTrait(cctx, rawActual, actual, traitName, args, structBindings, replace, line)) {
            return true;
        }

        String structName;
        List<TypeRef> genericArgs;
        RDefaultStruct struct;

        if (rawActual instanceof AppliedGenStructType applied) {
            structName = applied.base().getName();

            genericArgs = applied.args().stream().map(a -> cctx.resolveConcrete(a, line)).toList();

            if (!(actual instanceof StructType concrete)) {
                return false;
            }

            struct = cctx.getStruct(concrete.name());
        } else if (actual instanceof StructType st) {
            structName = st.name();
            genericArgs = List.of();
            struct = cctx.getStruct(structName);
        } else {
            return false;
        }

        Trait trait = cctx.getTrait(traitName);

        if (trait == null || struct == null || trait.typeParameters().size() != args.size()) {
            return false;
        }

        String key = structName + ":" + genericArgs.stream().map(TypeRef::getName).toList() + ":" + traitName + args.stream().map(TypeRef::getName).toList();

        if (!visiting.add(key)) {
            return true;
        }

        Map<String, TypeRef> implementationBindings = new HashMap<>();

        if (rawActual instanceof AppliedGenStructType applied) {
            List<String> names = applied.base().getGenericTypes().stream().map(TypeParameter::name).toList();

            if (names.size() != genericArgs.size()) {
                visiting.remove(key);
                return false;
            }

            for (int i = 0; i < names.size(); i++) {
                implementationBindings.put(names.get(i), genericArgs.get(i));
            }
        }

        Map<String, TypeRef> traitTypeBindings = trait.bind(args);

        boolean result = trait.functions().entrySet().stream().allMatch(e -> implementsFunction(cctx, struct, e.getKey(), e.getValue(), traitTypeBindings, implementationBindings, replace, visiting, line));

        visiting.remove(key);

        return result;
    }

    private static String simpleName(String s) {
        if (s.length() >= 2 && ((s.startsWith("\"") && s.endsWith("\"")) || (s.startsWith("'") && s.endsWith("'")))) {
            s = s.substring(1, s.length() - 1);
        }

        int colon = s.lastIndexOf(':');
        int dot = s.lastIndexOf('.');
        int separator = Math.max(colon, dot);

        return separator >= 0 && separator < s.length() - 1 ? s.substring(separator + 1) : s;
    }
}