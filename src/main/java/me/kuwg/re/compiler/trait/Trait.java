package me.kuwg.re.compiler.trait;

import me.kuwg.re.type.TypeRef;

import java.util.HashMap;
import java.util.List;
import java.util.Map;

public record Trait(String name, List<String> typeParameters, Map<String, TraitFunction> functions) {
    public Map<String, TypeRef> bind(final List<TypeRef> args) {
        Map<String, TypeRef> bindings = new HashMap<>();
        for (int i = 0; i < typeParameters.size(); i++) {
            bindings.put(typeParameters.get(i), args.get(i));
        }
        return bindings;
    }
}
