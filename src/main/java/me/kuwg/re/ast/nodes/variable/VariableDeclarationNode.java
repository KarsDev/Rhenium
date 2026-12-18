package me.kuwg.re.ast.nodes.variable;

import me.kuwg.re.ast.nodes.cast.CastNode;
import me.kuwg.re.ast.nodes.struct.StructFieldAccessNode;
import me.kuwg.re.ast.nodes.zero.ZeroInitializerNode;
import me.kuwg.re.ast.types.value.PointerValueNode;
import me.kuwg.re.ast.types.value.ValueNode;
import me.kuwg.re.compiler.CompilationContext;
import me.kuwg.re.compiler.struct.RDefaultStruct;
import me.kuwg.re.compiler.trait.Trait;
import me.kuwg.re.compiler.variable.RVariable;
import me.kuwg.re.error.errors.array.RArrayTypeIsNoneError;
import me.kuwg.re.error.errors.range.RRangeTypeError;
import me.kuwg.re.error.errors.trait.RInheritanceError;
import me.kuwg.re.error.errors.variable.RVariableIsNotMutableError;
import me.kuwg.re.error.errors.variable.RVariableNotFoundError;
import me.kuwg.re.error.errors.variable.RVariableReassignmentTypeError;
import me.kuwg.re.error.errors.variable.RVariableTypeError;
import me.kuwg.re.type.TypeRef;
import me.kuwg.re.type.builtin.BuiltinTypes;
import me.kuwg.re.type.iterable.arr.ArrayType;
import me.kuwg.re.type.iterable.range.RangeType;
import me.kuwg.re.type.struct.StructType;
import me.kuwg.re.type.trait.TraitType;

import java.util.Map;

public class VariableDeclarationNode extends ValueNode {
    private final VariableReference variable;
    private final boolean mutable;
    private final ValueNode value;
    private TypeRef type;

    public VariableDeclarationNode(final String fileName, final int line, final VariableReference variable, final boolean mutable, final TypeRef type, final ValueNode value) {
        super(fileName, line);
        this.variable = variable;
        this.mutable = mutable;
        this.type = type;
        this.value = value;
    }

    @Override
    public void replaceGenerics(final Map<String, TypeRef> generics, final CompilationContext cctx) {
        variable.replaceGenerics(generics, cctx);
        type = replaceGenericType(type, generics, cctx);
        value.replaceGenerics(generics, cctx);
    }

    @Override
    public String compileAndGet(final CompilationContext cctx) {
        var oldVar = variable.getVariable(cctx);

        if (variable instanceof StructFieldAccessNode && oldVar == null) {
            return new RVariableNotFoundError(variable.getCompleteName(), fileName, line).raise();
        }

        if (value instanceof ZeroInitializerNode zero && zero.getType() == null && type != null) {
            zero.setType(type);
        }

        String valueReg = value.compileAndGet(cctx);
        TypeRef valueType = value.getType();

        TypeRef targetType = type != null ? type : (oldVar != null ? oldVar.type() : valueType);

        if (targetType instanceof TraitType t) {
            checkTraitType(valueType, t, cctx);
        } else if (!targetType.equals(valueType)) {
            ValueNode castNode = new CastNode(fileName, line, targetType, value);
            valueReg = castNode.compileAndGet(cctx);
            valueType = targetType;
        }

        setType(valueType);

        if (oldVar != null) {
            cctx.emit("; Variable reassignment");
            return compileReassignment(cctx, oldVar, valueReg, valueType);
        }

        cctx.emit("; Variable declaration");
        return compileDeclaration(cctx, valueReg, valueType);
    }

    private String compileReassignment(final CompilationContext cctx, final RVariable oldVar, String valueReg, TypeRef valueType) {
        if (type != null) {
            new RVariableReassignmentTypeError(variable.getCompleteName(), fileName, line).raise();
        }

        if (!oldVar.mutable()) {
            new RVariableIsNotMutableError(variable.getCompleteName(), fileName, line).raise();
        }

        TypeRef varType = evalType(oldVar.type(), cctx, fileName, line);

        if (!varType.equals(valueType)) {
            ValueNode castNode = new CastNode(fileName, line, varType, value);
            valueReg = castNode.compileAndGet(cctx);
        }

        valueReg = cctx.ensureValue(value, valueReg);

        String targetAddr = oldVar.addrReg();

        String storeVal = valueReg.equals("0") && varType.isPointer() ? "null" : valueReg;
        cctx.emit("store " + varType.getLLVMName() + " " + storeVal + ", " + toPtr(varType.getLLVMName()) + targetAddr + " ; Reassign variable " + variable.getCompleteName());

        return valueReg;
    }

    private String compileDeclaration(final CompilationContext cctx, String valueReg, TypeRef valueType) {
        TypeRef varType = evalType(type == null || type instanceof TraitType ? valueType : type, cctx, fileName, line);

        if (valueType instanceof ArrayType arrType) {
            varType = new ArrayType(arrType.size(), arrType.getInner());
            if (arrType.getInner() == BuiltinTypes.NONE.getType()) {
                return new RArrayTypeIsNoneError(fileName, line).raise();
            }
        }

        String addrReg = "%" + RVariable.makeUnique(variable.getSimpleName());


        if (varType instanceof ArrayType && value instanceof VariableReference) {
            RVariable src = ((VariableReference) value).getVariable(cctx);
            if (src == null) {
                return new RVariableNotFoundError(((VariableReference) value).getCompleteName(), fileName, line).raise();
            }
            RVariable v = new RVariable(variable.getSimpleName(), mutable, true, varType, src.addrReg(), src.valueReg(), null);
            cctx.addVariable(v);
            return valueReg;
        }

        if (varType instanceof ArrayType arrType) {
            cctx.emitAlloca(addrReg + " = alloca " + varType.getLLVMName());

            if (arrType.isDynamic()) {
                cctx.emit("store " + varType.getLLVMName() + " " + valueReg + ", " + toPtr(varType.getLLVMName()) + " " + addrReg);
            } else {
                String arrayValue;
                if (value instanceof PointerValueNode) {
                    String srcLLVMType = value.getType().getLLVMName();
                    String castPtr = cctx.nextRegister();
                    cctx.emit(castPtr + " = bitcast " + toPtr(srcLLVMType) + valueReg + " to " + varType.getLLVMName() + "*");

                    String loadedArr = cctx.nextRegister();
                    cctx.emit(loadedArr + " = load " + varType.getLLVMName() + ", " + varType.getLLVMName() + "* " + castPtr);
                    arrayValue = loadedArr;
                } else {
                    arrayValue = valueReg;
                }
                cctx.emit("store " + varType.getLLVMName() + " " + arrayValue + ", " + toPtr(varType.getLLVMName()) + " " + addrReg);
            }

            String loaded = "%" + RVariable.makeUnique(variable.getSimpleName());
            cctx.emit(loaded + " = load " + varType.getLLVMName() + ", " + toPtr(varType.getLLVMName()) + addrReg);

            RVariable v = new RVariable(variable.getSimpleName(), mutable, true, varType, addrReg, loaded, null);
            cctx.addVariable(v);
            return valueReg;
        }

        if (varType instanceof StructType && value instanceof VariableReference) {
            RVariable src = ((VariableReference) value).getVariable(cctx);
            cctx.addVariable(new RVariable(variable.getSimpleName(), mutable, false, varType, src.addrReg(), src.valueReg(), null));
            return valueReg;
        }

        if (varType instanceof RangeType) {
            return new RRangeTypeError(fileName, line).raise();
        }

        cctx.emitAlloca(addrReg + " = alloca " + varType.getLLVMName());
        String storeVal = valueReg.equals("0") && varType.isPointer() ? "null" : valueReg;

        cctx.emit("store " + varType.getLLVMName() + " " + storeVal + ", " + toPtr(varType.getLLVMName()) + " " + addrReg);

        boolean ssaValue = canBindAsSsa(varType);
        String loaded;
        if (ssaValue) {
            loaded = storeVal;
        } else {
            loaded = "%" + RVariable.makeUnique(variable.getSimpleName());
            cctx.emit(loaded + " = load " + varType.getLLVMName() + ", " + toPtr(varType.getLLVMName()) + " " + addrReg);
        }

        RVariable v = new RVariable(variable.getSimpleName(), mutable, !ssaValue, varType, addrReg, loaded, null);
        cctx.addVariable(v);

        if (varType instanceof StructType st) {
            RDefaultStruct struct = cctx.getStruct(st.getName());
            if (struct != null && struct.getDestructor() != null) {
                cctx.registerDestructor(addrReg, struct.getDestructor());
            }
        }

        return valueReg;
    }

    // An immutable scalar can be read straight from its value register instead of being reloaded from its stack slot.
    private boolean canBindAsSsa(final TypeRef varType) {
        return !mutable
                && !(variable instanceof StructFieldAccessNode)
                && !(varType instanceof ArrayType)
                && !(varType instanceof StructType)
                && !(varType instanceof TraitType)
                && !(varType instanceof RangeType)
                && varType != BuiltinTypes.NONE.getType();
    }

    private void checkTraitType(TypeRef type, TraitType traitType, CompilationContext cctx) {
        Trait t = cctx.getTrait(traitType.getName());
        if (t == null) {
            new RInheritanceError("Trait not found: " + traitType.getName(), fileName, line).raise();
            return;
        }

        if (!(type instanceof StructType s)) {
            new RVariableTypeError(type.getName(), traitType.getName(), fileName, line).raise();
            return;
        }

        RDefaultStruct struct = cctx.getStruct(s.getName());
        if (!struct.inherited().contains(t.name()))
            new RVariableTypeError(type.getName(), traitType.getName(), fileName, line).raise();
    }

    @Override
    public void compile(final CompilationContext cctx) {
        compileAndGet(cctx);
    }

    @Override
    public void write(final StringBuilder sb, final String indent) {
        sb.append(indent).append("Variable Declaration: ").append(NEWLINE).append(indent).append(TAB).append("Name: ").append(NEWLINE);
        variable.write(sb, indent + TAB + TAB);
        sb.append(indent).append(TAB).append("Value: ").append(NEWLINE);
        value.write(sb, indent + TAB + TAB);
        if (type != null)
            sb.append(indent).append(TAB).append("Type: ").append(mutable ? "mut " : "").append(type.getName()).append(NEWLINE);
        else sb.append(indent).append(TAB).append("Type: mut ?").append(NEWLINE);
    }

    @Override
    public String toString() {
        return "VariableDeclarationNode{" + "mutable=" + mutable + ", variable=" + variable + ", type=" + type + ", value=" + value + '}';
    }

    @Override
    public VariableDeclarationNode clone() {
        return new VariableDeclarationNode(fileName, line, variable.clone(), mutable, type, value.clone());
    }
}
