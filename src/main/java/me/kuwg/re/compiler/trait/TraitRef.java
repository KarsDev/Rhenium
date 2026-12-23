package me.kuwg.re.compiler.trait;

import me.kuwg.re.type.TypeRef;

import java.util.List;

public record TraitRef(String name, List<TypeRef> args) {
    public static List<String> names(final List<TraitRef> refs) {
        return refs.stream().map(TraitRef::name).toList();
    }
}