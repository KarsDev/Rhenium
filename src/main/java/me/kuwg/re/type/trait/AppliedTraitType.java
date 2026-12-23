package me.kuwg.re.type.trait;

import me.kuwg.re.error.errors.RInternalError;
import me.kuwg.re.type.TypeRef;

import java.util.List;
import java.util.function.Function;

public record AppliedTraitType(String name, List<TypeRef> args) implements TypeRef {
    @Override
    public boolean isPrimitive() {
        return false;
    }

    @Override
    public boolean isCompatibleWith(final TypeRef other) {
        return equals(other);
    }

    @Override
    public long getSize() {
        throw new RInternalError();
    }

    @Override
    public String getName() {
        return name + "<" + String.join(", ", args.stream().map(TypeRef::getName).toList()) + ">";
    }

    @Override
    public String getLLVMName() {
        throw new RInternalError();
    }

    @Override
    public String getMangledName() {
        throw new RInternalError();
    }

    @Override
    public String getZeroValue() {
        throw new RInternalError();
    }

    @Override
    public TypeRef resolve(final Function<String, TypeRef> resolver) {
        return new AppliedTraitType(name, args.stream().map(a -> a.resolve(resolver)).toList());
    }
}
