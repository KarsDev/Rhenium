package me.kuwg.re.parser;

import me.kuwg.re.ast.AST;
import me.kuwg.re.ast.ASTNode;
import me.kuwg.re.ast.nodes.array.ArrayAccessNode;
import me.kuwg.re.ast.nodes.array.ArrayCreationNode;
import me.kuwg.re.ast.nodes.array.ArrayNode;
import me.kuwg.re.ast.nodes.array.ArraySetNode;
import me.kuwg.re.ast.nodes.async.AsyncDeclarationNode;
import me.kuwg.re.ast.nodes.blocks.BlockNode;
import me.kuwg.re.ast.nodes.blocks.ReturnNode;
import me.kuwg.re.ast.nodes.cast.CastNode;
import me.kuwg.re.ast.nodes.constants.*;
import me.kuwg.re.ast.nodes.copy.CopyNode;
import me.kuwg.re.ast.nodes.delete.DeleteNode;
import me.kuwg.re.ast.nodes.destructor.DestructorNode;
import me.kuwg.re.ast.nodes.enumeration.EnumDeclarationNode;
import me.kuwg.re.ast.nodes.expression.BinaryExpressionNode;
import me.kuwg.re.ast.nodes.expression.BitwiseNotNode;
import me.kuwg.re.ast.nodes.expression.IncDecExpressionNode;
import me.kuwg.re.ast.nodes.extern.NativeCPPNode;
import me.kuwg.re.ast.nodes.function.call.FunctionCallNode;
import me.kuwg.re.ast.nodes.function.call.GenericFunctionCallNode;
import me.kuwg.re.ast.nodes.function.call.StructFunctionCallNode;
import me.kuwg.re.ast.nodes.function.declaration.*;
import me.kuwg.re.ast.nodes.global.GlobalVariableDeclarationNode;
import me.kuwg.re.ast.nodes.instance.IsNode;
import me.kuwg.re.ast.nodes.ir.IRDeclarationNode;
import me.kuwg.re.ast.nodes.label.LabelBreakNode;
import me.kuwg.re.ast.nodes.label.LabelNode;
import me.kuwg.re.ast.nodes.lambda.LambdaDeclarationNode;
import me.kuwg.re.ast.nodes.len.LenNode;
import me.kuwg.re.ast.nodes.loop.*;
import me.kuwg.re.ast.nodes.module.UsingNode;
import me.kuwg.re.ast.nodes.namespace.NamespaceCallNode;
import me.kuwg.re.ast.nodes.namespace.NamespaceDeclarationNode;
import me.kuwg.re.ast.nodes.pointer.DereferenceAssignNode;
import me.kuwg.re.ast.nodes.pointer.DereferenceNode;
import me.kuwg.re.ast.nodes.pointer.PointerCreationNode;
import me.kuwg.re.ast.nodes.pointer.ReferenceNode;
import me.kuwg.re.ast.nodes.raise.RaiseNode;
import me.kuwg.re.ast.nodes.range.RangeNode;
import me.kuwg.re.ast.nodes.statement.*;
import me.kuwg.re.ast.nodes.string.StringNode;
import me.kuwg.re.ast.nodes.struct.*;
import me.kuwg.re.ast.nodes.struct.gen.GenStructDeclarationNode;
import me.kuwg.re.ast.nodes.struct.gen.GenStructImplNode;
import me.kuwg.re.ast.nodes.struct.gen.GenStructInitNode;
import me.kuwg.re.ast.nodes.ternary.TernaryOperatorNode;
import me.kuwg.re.ast.nodes.trait.TraitDeclarationNode;
import me.kuwg.re.ast.nodes.type.TypeofNode;
import me.kuwg.re.ast.nodes.variable.DirectVariableReferenceNode;
import me.kuwg.re.ast.nodes.variable.VariableDeclarationNode;
import me.kuwg.re.ast.nodes.variable.VariableReference;
import me.kuwg.re.ast.nodes.zero.ZeroInitializerNode;
import me.kuwg.re.ast.types.value.ValueNode;
import me.kuwg.re.compiler.function.RDefFunction;
import me.kuwg.re.compiler.function.RFunction;
import me.kuwg.re.compiler.generic.TypeParameter;
import me.kuwg.re.compiler.struct.RConstructor;
import me.kuwg.re.compiler.trait.TraitFunction;
import me.kuwg.re.compiler.trait.TraitRef;
import me.kuwg.re.compiler.variable.RParamValue;
import me.kuwg.re.compiler.variable.RStructField;
import me.kuwg.re.constants.Constants;
import me.kuwg.re.error.errors.array.RArrayTypeIsNoneError;
import me.kuwg.re.error.errors.expr.RImplNotFunctionError;
import me.kuwg.re.error.errors.parser.RParserError;
import me.kuwg.re.error.errors.range.RRangeTypeError;
import me.kuwg.re.module.ModuleLoadingHelper;
import me.kuwg.re.operator.BinaryOperators;
import me.kuwg.re.operator.ops.add.SubBO;
import me.kuwg.re.operator.ops.comp.EqualsBO;
import me.kuwg.re.operator.ops.comp.NotEqualsBO;
import me.kuwg.re.token.Token;
import me.kuwg.re.token.TokenType;
import me.kuwg.re.type.TypeRef;
import me.kuwg.re.type.builtin.BuiltinTypes;
import me.kuwg.re.type.generic.GenericType;
import me.kuwg.re.type.iterable.arr.ArrayType;
import me.kuwg.re.type.iterable.range.RangeType;
import me.kuwg.re.type.lambda.LambdaType;
import me.kuwg.re.type.ptr.PointerType;
import me.kuwg.re.type.struct.AppliedGenStructType;
import me.kuwg.re.type.struct.GenStructType;
import me.kuwg.re.type.struct.StructType;
import me.kuwg.re.type.trait.AppliedTraitType;
import me.kuwg.re.type.trait.GenTraitType;
import me.kuwg.re.type.trait.TraitType;
import me.kuwg.re.type.undefined.UndefinedType;

import java.util.*;
import java.util.function.Function;

import static me.kuwg.re.token.TokenType.*;

public final class ASTParser {
    private static int IgnoredVariableCount = 0;

    public final Map<String, TypeRef> typeMap;
    private final String fileName;
    private Token[] tokens;
    private final boolean initial;
    private final boolean noDefaults;
    private final ModuleLoadingHelper loader;
    private List<String> currentGenericTypes = new ArrayList<>();
    private int tokenIndex;

    public ASTParser(final String fileName, final Token[] tokens, final ModuleLoadingHelper loader, final boolean noDefaults) {
        this.fileName = fileName;
        this.tokens = tokens;
        this.loader = loader;
        this.initial = true;
        this.noDefaults = noDefaults;
        this.typeMap = new HashMap<>();
        loader.extractNatives();
    }

    public ASTParser(final String fileName, final Token[] tokens, final Map<String, TypeRef> typeMap, final ModuleLoadingHelper loader) {
        this.fileName = fileName;
        this.tokens = tokens;
        this.loader = loader;
        this.initial = false;
        this.noDefaults = false;
        this.typeMap = typeMap;
    }

    private void includeInitialModules(AST ast) {
        loader.collectModuleTypes(fileName, 0, fileName, Constants.Parser.DEFAULT_MODULE_NAME, null, typeMap).forEach(typeMap::putIfAbsent);
        ast.addChild(new UsingNode(fileName, 0, Constants.Parser.DEFAULT_MODULE_NAME, null));
    }

    public AST parse() {
        if (fileName.replace("\\", "/").endsWith("/mod.re")) {
            return parseModFile();
        }

        AST ast = new AST(fileName);

        if (initial && !noDefaults) {
            includeInitialModules(ast);
        }

        collectTypesOnly();
        tokenIndex = 0;

        while (!tokens[tokenIndex].matches(EOF)) {
            ASTNode node = parseStatement();
            if (node != null) {
                ast.addChild(node);
            } else {
                break;
            }
        }

        return ast;
    }

    private AST parseModFile() {
        AST ast = new AST(fileName);
        removeNewlines();

        while (!outOfBounds(0)) {
            removeNewlines();
            int line = line();
            if (!matchAndConsume(KEYWORD, "export")) {
                return new RParserError("Use only 'export <file>' in module", fileName, line).raise();
            }

            String modName = identifier();
            if (!outOfBounds(0) && !match(NEWLINE)) {
                return new RParserError("Invalid syntax in module. Please use \"export <file>\"", fileName, line).raise();
            }

            ast.addChild(new UsingNode(fileName, line, modName, "self"));
        }

        return ast;
    }

    private BlockNode parseBlock() {
        removeNewlines();

        if (!match(INDENT)) {
            return new RParserError("Expected indented block", fileName, line()).raise();
        }

        consume();

        List<ASTNode> statements = new ArrayList<>();

        while (!match(EOF) && !match(DEDENT)) {
            removeNewlines();

            if (match(EOF) || match(DEDENT)) break;

            ASTNode stmt = parseStatement();
            if (stmt == null) break;
            statements.add(stmt);
        }

        if (match(EOF)) return new BlockNode(fileName, statements);
        if (match(DEDENT)) {
            consume();
        } else {
            return new RParserError("Expected dedent to close block", fileName, line()).raise();
        }

        return new BlockNode(fileName, statements);
    }

    private ValueNode parseExpression(int minPrecedence) {
        ValueNode left = parsePrimary();

        while (match(OPERATOR)) {
            int line = line();

            if (match(OPERATOR, ".")) {
                left = parseSubExpr(line, false, null, left);
                continue;
            }

            String opSymbol = current().value();

            var op = BinaryOperators.getBySymbol(opSymbol);

            if (op == null) break;

            if (op.getPrecedence() < minPrecedence) break;
            consume();
            ValueNode right = parseExpression(op.getPrecedence() + 1);

            left = new BinaryExpressionNode(line, fileName, left, op, right);
        }

        if (matchAndConsume(KEYWORD, "is")) {
            if (matchAndConsume(OPERATOR, "not")) {
                if (match(KEYWORD, "null")) {
                    return parseIsNull(left, true);
                }

                TypeRef type = parseType(false);
                return new BinaryExpressionNode(line(), fileName, new IsNode(fileName, line(), left, type),
                        EqualsBO.INSTANCE, new BooleanNode(fileName, line(), false));
            }
            if (match(KEYWORD, "null")) {
                return parseIsNull(left, false);
            }

            TypeRef type = parseType(false);
            return new IsNode(fileName, line(), left, type);
        }

        if (matchAndConsume(KEYWORD, "if")) return parseTernaryOperator(left);

        return left;
    }

    private @SubFunc ValueNode parseIsNull(final ValueNode value, final boolean not) {
        int line = consume().line();
        if (not) {
            return new BinaryExpressionNode(line, fileName, value, NotEqualsBO.INSTANCE, new NullNode(fileName, line));
        } else {
            return new BinaryExpressionNode(line, fileName, value, EqualsBO.INSTANCE, new NullNode(fileName, line));
        }
    }

    private ASTNode parseStatement() {
        removeNewlines();

        if (outOfBounds(0)) return null;

        int line = line();

        ASTNode n = switch (current().type()) {
            case INDENT -> new RParserError("Unexpected indent", fileName, line).raise();
            case KEYWORD -> parseKeyword();
            case IDENTIFIER -> parseIdentifier(false);
            case NUMBER -> parseNumber();
            case STRING -> parseString();
            case CHARACTER -> parseCharacter();
            case OPERATOR -> {
                if (matchAndConsume(OPERATOR, "@")) yield parseDereferenceOperator();
                else if (matchAndConsume(OPERATOR, "~")) yield parseBitwiseNotOperator();
                else if (matchAndConsume(OPERATOR, "++")) yield parsePreIncrementOperator();
                else if (matchAndConsume(OPERATOR, "--")) yield parsePreDecrementOperator();
                else
                    yield new RParserError("Unexpected operator in statement: " + current().value(), fileName, line).raise();
            }
            case DIVIDER -> parseDivider();
            default ->
                    new RParserError("Unexpected token: " + current().value() + ", type: " + current().type(), fileName, line).raise();
        };

        if (match(EOF) || match(DEDENT)) {
            return n;
        }
        if (!previous().matches(DEDENT)) {
            if (!match(NEWLINE)) {
                return new RParserError("Expected newline after statement, got " + current().value(), fileName, line()).raise();
            }
            consume();
        }

        return n;
    }

    private ValueNode parsePrimary() {
        ValueNode node;

        Token token = current();
        switch (token.type()) {
            case NUMBER -> node = parseNumber();
            case STRING -> node = parseString();
            case IDENTIFIER -> {
                ASTNode n2 = parseIdentifier(false);
                if (!(n2 instanceof ValueNode v)) return new RParserError("Expected a value", fileName, line()).raise();
                node = v;
            }
            case OPERATOR -> {
                switch (token.value()) {
                    case "@" -> {
                        consume();
                        node = parseDereferenceOperator();
                    }
                    case "-" -> {
                        consume();
                        if (match(NUMBER)) {
                            String num = consume().value();
                            node = new NumberNode(fileName, line(), "-" + num);
                        } else {
                            node = new BinaryExpressionNode(line(), fileName, NumberNode.ZERO, SubBO.INSTANCE, parseUnaryOperand());
                        }
                    }
                    case "+" -> {
                        consume();
                        if (match(NUMBER)) {
                            String num = consume().value();
                            node = new NumberNode(fileName, line(), num);
                        } else {
                            node = parseUnaryOperand();
                        }
                    }
                    case "~" -> {
                        consume();
                        node = parseBitwiseNotOperator();
                    }
                    case "not" -> {
                        consume();
                        node = new BinaryExpressionNode(line(), fileName, parseExpression(EqualsBO.INSTANCE.getPrecedence()),
                                EqualsBO.INSTANCE, new BooleanNode(fileName, line(), false));
                    }
                    case "++" -> {
                        consume();
                        node = parsePreIncrementOperator();
                    }
                    case "--" -> {
                        consume();
                        node = parsePreDecrementOperator();
                    }
                    default -> {
                        return new RParserError("Unexpected operator: " + token.value(), fileName, line()).raise();
                    }
                }
            }
            case DIVIDER -> {
                if (matchAndConsume(DIVIDER, "[")) {
                    node = parseArrayDeclaration();
                } else if (matchAndConsume(DIVIDER, "(")) {
                    node = parseExpression(0);
                    if (!matchAndConsume(DIVIDER, ")")) {
                        return new RParserError("Expected ')'", fileName, line()).raise();
                    }
                } else {
                    return new RParserError("Unexpected divider: " + token.value(), fileName, line()).raise();
                }
            }
            case BOOLEAN -> {
                if (matchAndConsume(BOOLEAN, "true")) {
                    return new BooleanNode(fileName, previous().line(), true);
                } else if (matchAndConsume(BOOLEAN, "false")) {
                    return new BooleanNode(fileName, previous().line(), false);
                } else {
                    return new RParserError("Expected boolean value", fileName, line()).raise();
                }
            }
            case KEYWORD -> {
                ASTNode n2 = parseKeyword();
                if (n2 instanceof ValueNode value) {
                    node = value;
                } else {
                    return new RParserError("Expected value", fileName, n2.getLine()).raise();
                }
            }
            case CHARACTER -> node = parseCharacter();
            default -> {
                return new RParserError("Unexpected token: " + current().value() + ", type: " + current().type(), fileName, line()).raise();
            }
        }

        int line = outOfBounds(0) ? 0 : line();

        while (true) {
            if (match(DIVIDER, "(")) {
                var args = parseParamsCall();
                if (!(node instanceof DirectVariableReferenceNode vr)) {
                    return new RParserError("Expected reference for function call", fileName, line).raise();
                }
                node = new FunctionCallNode(fileName, line, vr.getSimpleName(), args);
            } else if (match(DIVIDER, "[")) {
                consume();
                node = parseClosingArrayOperation(line, node);
            } else if (match(OPERATOR, "@")) {
                consume();
                if (matchAndConsume(OPERATOR, "=")) {
                    ValueNode value = parseValue();
                    node = new DereferenceAssignNode(fileName, line, node, value);
                } else {
                    if (!(node instanceof VariableReference vr)) {
                        return new RParserError("Expected any type of variable reference for pointer type declaration", fileName, line()).raise();
                    }
                    node = new DereferenceNode(fileName, line, vr);
                }
            } else {
                break;
            }
        }

        return node;
    }

    private ValueNode parseValue() {
        return parseExpression(0);
    }

    private ValueNode parseUnaryOperand() {
        ValueNode operand = parsePrimary();
        while (match(OPERATOR, ".")) {
            operand = parseSubExpr(line(), false, null, operand);
        }
        return operand;
    }

    private ASTNode parseKeyword() {
        var kw = consume().value();

        return switch (kw) {
            case "_Builtin" -> parse_BuiltinKeyword();
            case "_IR" -> parse_IRKeyword();
            case "using" -> parseUsingKeyword();
            case "ptr" -> parsePtrKeyword();
            case "while" -> parseWhileKeyword();
            case "break" -> parseBreakKeyword();
            case "continue" -> parseContinueKeyword();
            case "func" -> parseFuncKeyword(false);
            case "for" -> parseForKeyword();
            case "range" -> parseRangeKeyword();
            case "return" -> parseReturnKeyword();
            case "struct" -> parseStructKeyword(false);
            case "init" -> parseInitKeyword();
            case "if" -> parseIfKeyword();
            case "sizeof" -> parseSizeofKeyword();
            case "len" -> parseLenKeyword();
            case "cast" -> parseCastKeyword();
            case "typeof" -> parseTypeofKeyword();
            case "impl" -> parseImplKeyword();
            case "self" -> parseIdentifier(true);
            case "global" -> parseGlobal();
            case "raise" -> parseRaise();
            case "try" -> parseTry();
            case "_NativeCPP" -> parse_NativeCPPKeyword();
            case "null" -> parseNullKeyword();
            case "async" -> parseAsyncKeyword();
            case "generic" -> parseGenericKeyword();
            case "this" -> parseThisKeyword();
            case "match" -> parseMatchKeyword();
            case "lambda" -> parseLambdaKeyword();
            case "namespace" -> parseNamespaceKeyword();
            case "type" -> parseTypeKeyword();
            case "enum" -> parseEnumKeyword();
            case "extern" -> parseExternKeyword();
            case "trait" -> parseTraitKeyword(false);
            case "copy" -> parseCopyKeyword();
            case "delete" -> parseDeleteKeyword();
            case "zero" -> parseZeroKeyword();
            case "label" -> parseLabelKeyword();
            default -> new RParserError("Unexpected keyword: " + kw, fileName, line()).raise();
        };
    }

    private ASTNode parseIdentifier(boolean self) {
        int line = line();
        String name = self ? "self" : consume().value();

        ValueNode node = new DirectVariableReferenceNode(fileName, line, name);

        node = parseSubExpr(line, self, name, node);

        return node;
    }

    private @SubFunc ValueNode parseVariableAssignment(int line, VariableReference variable) {
        return switch (current().value()) {
            case "=" -> {
                consume();
                yield new VariableDeclarationNode(fileName, line, variable, false, null, parseValue());
            }
            case ":" -> {
                consume();

                boolean mutable = matchAndConsume(KEYWORD, "mut");

                TypeRef type;

                if (!match(OPERATOR, "=")) type = parseType(false);
                else type = null;

                if (type == BuiltinTypes.NONE.getType()) {
                    yield new RParserError("Variables cannot be declared with type 'none'", fileName, line).raise();
                }

                if (!matchAndConsume(OPERATOR, "=")) {
                    yield new RParserError("Expected '=' for variable assignment", fileName, line()).raise();
                }

                ValueNode value = parseValue();
                yield new VariableDeclarationNode(fileName, line, variable, mutable, type, value);
            }

            default -> new RParserError("TODO var reference or other assignment ops", fileName, line()).raise();
        };
    }

    private ValueNode parseNumber() {
        return new NumberNode(fileName, line(), consume().value());
    }

    private @SubFunc ASTNode parse_BuiltinKeyword() {
        int line = line();

        if (matchAndConsume(KEYWORD, "struct")) return parseStructKeyword(true);

        boolean keepName = matchAndConsume(KEYWORD, "global");

        if (!matchAndConsume(KEYWORD, "func")) {
            return new RParserError("Expected 'func' for builtin function declaration", fileName, line).raise();
        }

        String name = identifier();

        var params = parseParamsDeclare(false);

        if (!matchAndConsume(OPERATOR, "->")) {
            return new RParserError("Expected \"->\" for builtin function type declaration", fileName, line).raise();
        }

        TypeRef returnType = parseType(false);

        boolean inline = matchAndConsume(KEYWORD, "inline");

        if (!matchAndConsume(OPERATOR, "=")) {
            return new RParserError("Expected '=' for builtin function declaration", fileName, line).raise();
        }

        if (!match(STRING)) {
            return new RParserError("Expected string literal for builtin function body", fileName, line).raise();
        }

        String body = consume().value();

        return new BuiltinFunctionDeclarationNode(fileName, line, keepName, name, params, returnType, inline, body);
    }

    private @SubFunc ASTNode parse_IRKeyword() {
        int line = line();

        if (!match(STRING)) {
            return new RParserError("Expected string literal for IR declaration", fileName, line).raise();
        }

        return new IRDeclarationNode(fileName, line, consume().value());
    }

    private ValueNode parseString() {
        return new StringNode(fileName, line(), consume().value());
    }

    private @SubFunc ASTNode parseUsingKeyword() {
        int line = line();

        StringBuilder name = new StringBuilder(identifier());

        while (matchAndConsume(OPERATOR, ".")) {
            name.append("/").append(identifier());
        }

        String pkg;

        if (matchAndConsume(OPERATOR, "in")) {
            if (matchAndConsume(KEYWORD, "self")) {
                pkg = "self";
            } else if (!match(STRING)) {
                return new RParserError("Expected string literal for using package", fileName, line).raise();
            } else {
                pkg = consume().value();
            }
        } else {
            pkg = null;
        }

        loader.collectModuleTypes(fileName, line, fileName, name.toString(), pkg, typeMap).forEach(typeMap::putIfAbsent);

        return new UsingNode(fileName, line, name.toString(), pkg);
    }

    private @SubFunc ASTNode parsePtrKeyword() {
        int line = line();

        if (!matchAndConsume(DIVIDER, "("))
            return new RParserError("Expected '(' for pointer type declaration", fileName, line).raise();

        ValueNode value = parseValue();

        if (!matchAndConsume(DIVIDER, ")"))
            return new RParserError("Expected ')' for pointer type declaration", fileName, line).raise();

        if (value instanceof NumberNode n) return new PointerCreationNode(fileName, line, n);

        if (!(value instanceof VariableReference vr))
            return new RParserError("Expected any type of variable reference for pointer type declaration", fileName, line).raise();

        return new ReferenceNode(fileName, line, vr);
    }

    private @SubFunc ValueNode parseDereferenceOperator() {
        int line = line();
        VariableReference holder;

        if (matchAndConsume(KEYWORD, "self")) {
            holder = new DirectVariableReferenceNode(fileName, line, "self");
        } else if (matchAndConsume(KEYWORD, "this")) {
            holder = new DereferenceNode(fileName, line, new DirectVariableReferenceNode(fileName, line, "self"));
        } else if (matchAndConsume(DIVIDER, "(")) {
            ASTNode v = parseValue();
            if (!(v instanceof VariableReference vr))
                return new RParserError("Expected variable reference for dereference operator", fileName, line).raise();
            holder = vr;
            if (!matchAndConsume(DIVIDER, ")")) return new RParserError("Expected ')'", fileName, line).raise();
        } else {
            holder = new DirectVariableReferenceNode(fileName, line, identifier());
        }

        if (match(OPERATOR, ".")) {
            return parseSubExpr(line, false, null, holder);
        }

        if (match(OPERATOR, ":")) {
            return new RParserError("You can't declare mutability or type with dereference operator", fileName, line).raise();
        }

        if (matchAndConsume(OPERATOR, "=")) {
            ValueNode v2 = parseValue();
            return new DereferenceAssignNode(fileName, line, holder, v2);
        }

        return new DereferenceNode(fileName, line, holder);
    }

    private @SubFunc ASTNode parseWhileKeyword() {
        int line = line();

        ValueNode condition = parseValue();

        if (!matchAndConsume(OPERATOR, ":")) {
            return new RParserError("Expected ':' after while loop condition", fileName, line()).raise();
        }

        var block = parseBlock();

        return new WhileNode(fileName, line, condition, block);
    }

    private @SubFunc ASTNode parseBreakKeyword() {
        if (match(IDENTIFIER)) {
            String name = identifier();
            return new LabelBreakNode(fileName, previous().line(), name);
        }

        return new BreakNode(fileName, previous().line());
    }

    private @SubFunc ASTNode parseContinueKeyword() {
        return new ContinueNode(fileName, previous().line());
    }

    private @SubFunc ASTNode parseFuncKeyword(boolean extern) {
        int line = line();

        String name = identifier();

        var params = parseParamsDeclare(false);
        TypeRef returnType = matchAndConsume(OPERATOR, "->") ? parseType(false) : BuiltinTypes.NONE.getType();
        boolean inline = matchAndConsume(KEYWORD, "inline");

        if (!matchAndConsume(OPERATOR, ":")) {
            return new RParserError("Expected ':' for function declaration", fileName, line).raise();
        }

        BlockNode block = parseBlock();

        FunctionDeclarationNode fdn = new FunctionDeclarationNode(fileName, line, false, name, params, inline, extern, returnType, block);

        if (fdn.isMain() && inline) {
            return new RParserError("Cannot inline main function", fileName, line).raise();
        }

        return fdn;
    }

    private @SubFunc ASTNode parseForKeyword() {
        int line = line();

        String name = parseOptionalVariableName();

        if (!matchAndConsume(OPERATOR, "in")) {
            return new RParserError("Expected 'in' for for loop", fileName, line).raise();
        }

        var collection = parseValue();

        if (!matchAndConsume(OPERATOR, ":")) {
            return new RParserError("Expected ':' after for loop collection", fileName, line()).raise();
        }

        var block = parseBlock();

        return new ForLoopNode(fileName, line, name, collection, block);
    }

    private @SubFunc ASTNode parseRangeKeyword() {
        int line = line();

        if (!matchAndConsume(DIVIDER, "(")) {
            return new RParserError("Expected '(' for range declaration", fileName, line()).raise();
        }

        ValueNode first = parseValue();

        if (matchAndConsume(DIVIDER, ")")) {
            return new RangeNode(fileName, line, new NumberNode(fileName, line, "0"), first, new NumberNode(fileName, line, "1"));
        }

        if (!matchAndConsume(DIVIDER, ",")) {
            return new RParserError("Expected ',' or ')' in range declaration", fileName, line()).raise();
        }

        ValueNode second = parseValue();

        if (matchAndConsume(DIVIDER, ")")) {
            return new RangeNode(fileName, line, first, second, new NumberNode(fileName, line, "1"));
        }

        if (!matchAndConsume(DIVIDER, ",")) {
            return new RParserError("Expected ',' before step in range", fileName, line()).raise();
        }

        ValueNode step = parseValue();

        if (!matchAndConsume(DIVIDER, ")")) {
            return new RParserError("Expected ')' at end of range", fileName, line()).raise();
        }

        return new RangeNode(fileName, line, first, second, step);
    }

    private @SubFunc ASTNode parseReturnKeyword() {
        int line = line();

        if (match(KEYWORD, "none") || match(NEWLINE)) {
            consume();
            return new ReturnNode(fileName, line, null);
        }

        ValueNode value = outOfBounds(0) ? null : parseValue();
        return new ReturnNode(fileName, line, value);
    }

    private @SubFunc List<TraitRef> parseInherits() {
        List<TraitRef> inherited = new ArrayList<>();
        if (matchAndConsume(KEYWORD, "inherits")) {
            do {
                String name = identifier();
                List<TypeRef> args = new ArrayList<>();
                if (matchAndConsume(OPERATOR, "<")) {
                    do {
                        args.add(parseType(false));
                    } while (matchAndConsume(DIVIDER, ","));

                    if (!consumeGenericClose())
                        return new RParserError("Expected '>' for generic trait", fileName, line()).raise();
                }
                inherited.add(new TraitRef(name, args));
            } while (matchAndConsume(DIVIDER, ","));
        }
        return inherited;
    }

    private @SubFunc ASTNode parseStructKeyword(boolean builtin) {
        int line = line();
        String name = identifier();

        List<TraitRef> inherited = parseInherits();

        if (!matchAndConsume(OPERATOR, ":")) {
            return new RParserError("Expected ':' for struct declaration", fileName, line()).raise();
        }
        if (!match(NEWLINE)) {
            return new RParserError("Expected newline after struct declaration", fileName, line()).raise();
        }
        consume();

        if (!match(INDENT)) {
            return new RParserError("Expected indent for struct field declaration", fileName, line()).raise();
        }
        consume();

        List<RStructField> fields = new ArrayList<>();
        List<TypeRef> types = new ArrayList<>();

        while (!match(EOF)) {
            removeNewlines();
            if (match(DEDENT)) {
                consume();

                if (match(INDENT)) {
                    consume();
                    continue;
                } else {
                    break;
                }
            }

            if (outOfBounds(0)) break;

            String fieldName = identifier();

            if (!matchAndConsume(OPERATOR, ":")) {
                return new RParserError("Expected ':' for struct field declaration", fileName, line()).raise();
            }

            boolean mutable = matchAndConsume(KEYWORD, "mut");

            TypeRef fieldType = parseType(false);

            fields.add(new RStructField(fieldName, mutable, fieldType));
            types.add(fieldType);
        }

        var type = new StructType(name, types);

        addType(name, type);
        return new StructDeclarationNode(fileName, line, builtin, name, inherited, type, fields);
    }

    private @SubFunc ASTNode parseInitKeyword() {
        int line = line();

        if (matchAndConsume(KEYWORD, "arr")) {
            if (!matchAndConsume(OPERATOR, "->")) {
                return new RParserError("Expected '->' for array type declaration", fileName, line()).raise();
            }
            return parseArrayCreation(parseType(false));
        }

        if (match(DIVIDER, "(")) {
            var params = parseParamsDeclare(false);

            if (!matchAndConsume(OPERATOR, ":")) {
                new RParserError("Expected ':' for function declaration", fileName, line()).raise();
            }

            BlockNode block = parseBlock();
            return new ConstructorDeclarationNode(fileName, line, params, block);
        }

        String name = identifier();

        if (matchAndConsume(OPERATOR, "<")) {
            return parseGenStructInit(name);
        }

        if (!match(DIVIDER, "(")) {
            return new RParserError("Expected '(' for struct initialization", fileName, line()).raise();
        }

        if (!matchAndConsume(DIVIDER, "(")) {
            return new RParserError("Expected '(' for parameters call", fileName, line()).raise();
        }

        if (matchAndConsume(DIVIDER, ")")) {
            return new StructInitNode(fileName, line, name, List.of());
        }

        List<RParamValue> args = parseRParamValues();

        if (!matchAndConsume(DIVIDER, ")")) {
            return new RParserError("Expected ')' for parameters call", fileName, line()).raise();
        }

        return new StructInitNode(fileName, line, name, args);
    }

    private @SubFunc IfStatementNode parseIfKeyword() {
        int line = line();
        ValueNode condition = parseValue();
        if (!matchAndConsume(OPERATOR, ":")) {
            return new RParserError("Expected ':' after if condition", fileName, line()).raise();
        }

        BlockNode block = parseBlock();

        if (!matchAndConsume(KEYWORD, "else")) {
            return new IfStatementNode(fileName, line, condition, block, null, null);
        }

        if (matchAndConsume(KEYWORD, "if")) {
            IfStatementNode elif = parseIfKeyword();
            return new IfStatementNode(fileName, line, condition, block, elif, null);
        }

        if (!matchAndConsume(OPERATOR, ":")) {
            return new RParserError("Expected ':' after else block", fileName, line()).raise();
        }

        BlockNode elseBlock = parseBlock();

        return new IfStatementNode(fileName, line, condition, block, null, elseBlock);
    }

    private @SubFunc ASTNode parseSizeofKeyword() {
        int line = line();
        if (!matchAndConsume(DIVIDER, "("))
            return new RParserError("Expected '(' for sizeof expression", fileName, line()).raise();

        Optional<TypeRef> type = parseOptionalType();

        if (type.isPresent()) {
            if (!matchAndConsume(DIVIDER, ")"))
                return new RParserError("Expected ')' for sizeof expression", fileName, line()).raise();

            return new SizeofNode(fileName, line, type.get());
        }

        ValueNode value = parseValue();

        if (!matchAndConsume(DIVIDER, ")"))
            return new RParserError("Expected ')' for sizeof expression", fileName, line()).raise();
        return new SizeofNode(fileName, line, value);
    }

    private @SubFunc ASTNode parseLenKeyword() {
        int line = line();
        if (!matchAndConsume(DIVIDER, "("))
            return new RParserError("Expected '(' for len expression", fileName, line()).raise();

        ValueNode value = parseValue();

        if (!matchAndConsume(DIVIDER, ")"))
            return new RParserError("Expected ')' for len expression", fileName, line()).raise();
        return new LenNode(fileName, line, value);
    }

    private ValueNode parseCharacter() {
        String value = consume().value();
        if (value.length() != 1) {
            return new RParserError("Expected single character literal", fileName, line()).raise();
        }
        return new CharacterNode(fileName, line(), value.charAt(0));
    }

    private @SubFunc ASTNode parseCastKeyword() {
        int line = line();

        if (!matchAndConsume(OPERATOR, "<"))
            return new RParserError("Expected '<' for cast expression", fileName, line()).raise();

        TypeRef type = parseType(false);

        if (!consumeGenericClose())
            return new RParserError("Expected '>' for cast expression", fileName, line()).raise();

        if (!matchAndConsume(DIVIDER, "("))
            return new RParserError("Expected '(' for cast expression", fileName, line()).raise();

        ValueNode value = parseValue();

        if (!matchAndConsume(DIVIDER, ")"))
            return new RParserError("Expected ')' for cast expression", fileName, line()).raise();

        return new CastNode(fileName, line, type, value);
    }

    private @SubFunc ASTNode parseTypeofKeyword() {
        int line = line();
        if (!matchAndConsume(DIVIDER, "("))
            return new RParserError("Expected '(' for typeof expression", fileName, line()).raise();

        ValueNode value = parseValue();

        if (!matchAndConsume(DIVIDER, ")"))
            return new RParserError("Expected ')' for typeof expression", fileName, line()).raise();
        return new TypeofNode(fileName, line, value);
    }

    private @SubFunc ASTNode parseImplKeyword() {
        int line = line();

        String name = identifier();

        TypeRef tmp = typeMap.get(name);

        if (!matchAndConsume(OPERATOR, ":") && !(tmp instanceof GenStructType)) {
            return new RParserError("Expected ':' for impl declaration", fileName, line).raise();
        }

        if (tmp instanceof GenStructType gen) return parseGenericImpl(line, gen);

        if (!(tmp instanceof StructType struct))
            return new RParserError("Struct not found: '" + name + "' for impl declaration", fileName, line).raise();

        BlockNode block = parseBlock();

        var iterator = block.getNodes().iterator();

        List<RConstructor> constructors = new ArrayList<>();

        BlockNode destructor = null;

        while (iterator.hasNext()) {
            var next = iterator.next();

            if (next.getClass().getSimpleName().contains("Gen")) {
                return new RParserError("Generic functions in structs are not supported", fileName, line).raise();
            } else if (next.getClass().getSimpleName().contains("FunctionDeclarationNode")) {
                continue;
            } else if (next instanceof DestructorNode dn) {
                iterator.remove();
                if (destructor != null) {
                    return new RParserError("Destructor already declared", fileName, line).raise();
                }
                destructor = dn.getBlock();
                continue;
            }

            if (!(next instanceof ConstructorDeclarationNode cdn)) {
                return new RImplNotFunctionError(fileName, next.getLine()).raise();
            }

            iterator.remove();

            String constructorName = "constructor." + constructors.size();
            RConstructor constructor = new RConstructor(constructorName, cdn.getParameters(), cdn.getBlock());
            constructors.add(constructor);
        }

        return new StructImplNode(fileName, line, struct, constructors, block.getNodes(), destructor);
    }

    private @SubFunc ASTNode parseGlobal() {
        int line = line();
        String name = identifier();

        TypeRef type = null;

        if (matchAndConsume(OPERATOR, ":")) {
            if (matchAndConsume(KEYWORD, "mut"))
                return new RParserError("Global variables cannot be mutable", fileName, line).raise();
            type = parseType(false);
        }

        if (!matchAndConsume(OPERATOR, "=")) {
            return new RParserError("Expected '=' for global variable declaration", fileName, line).raise();
        }

        var value = parseValue();

        return new GlobalVariableDeclarationNode(fileName, line, name, type, value);
    }

    private @SubFunc ASTNode parseRaise() {
        int line = line();

        ValueNode value;

        if (matchAndConsume(KEYWORD, "none")) {
            value = null;
        } else {
            value = parseValue();
        }

        return new RaiseNode(fileName, line, value);
    }

    private @SubFunc ASTNode parseTry() {
        int line = line();

        if (!matchAndConsume(OPERATOR, ":"))
            return new RParserError("Expected ':' for try declaration", fileName, line).raise();

        BlockNode tryBlock = parseBlock();

        List<TryCatchNode.CatchClause> clauses = new ArrayList<>();

        do {
            if (!matchAndConsume(KEYWORD, "catch"))
                return new RParserError("Expected catch block after try declaration", fileName, line).raise();

            TypeRef catched = parseOptionalType().orElse(null);

            String variable = catched != null && match(IDENTIFIER) ? identifier() : null;

            if (!matchAndConsume(OPERATOR, ":"))
                return new RParserError("Expected ':' for catch declaration", fileName, line).raise();

            BlockNode catchBlock = parseBlock();

            clauses.add(new TryCatchNode.CatchClause(catched, variable, catchBlock));
        } while (match(KEYWORD, "catch"));

        return new TryCatchNode(fileName, line, tryBlock, clauses);
    }

    private @SubFunc ASTNode parse_NativeCPPKeyword() {
        return parseExtern(true);
    }

    private ASTNode parseNullKeyword() {
        return new NullNode(fileName, previous().line());
    }

    private @SubFunc ValueNode parseBitwiseNotOperator() {
        int line = line();
        ValueNode value = parsePrimary();

        return new BitwiseNotNode(fileName, line, value);
    }

    private @SubFunc ValueNode parsePreIncrementOperator() {
        int line = line();
        ValueNode value = parsePrimary();

        if (!(value instanceof VariableReference r)) {
            return new RParserError("Expected variable reference for pre increment operator", fileName, line).raise();
        }

        return new IncDecExpressionNode(fileName, line, IncDecExpressionNode.IncDecOperator.INCREMENT, IncDecExpressionNode.IncDecPosition.PREFIX, r);
    }

    private @SubFunc ValueNode parsePreDecrementOperator() {
        int line = line();
        ValueNode value = parsePrimary();

        if (!(value instanceof VariableReference r)) {
            return new RParserError("Expected variable reference for pre decrement operator", fileName, line).raise();
        }

        return new IncDecExpressionNode(fileName, line, IncDecExpressionNode.IncDecOperator.DECREMENT, IncDecExpressionNode.IncDecPosition.PREFIX, r);
    }

    private @SubFunc ASTNode parseDivider() {
        int line = line();

        if (!matchAndConsume(DIVIDER, "(")) {
            return new RParserError("Unexpected divider: " + current().value(), fileName, line).raise();
        }
        ValueNode value = parseValue();

        if (!matchAndConsume(DIVIDER, ")")) {
            return new RParserError("Expected closing divider ')'", fileName, line).raise();
        }

        return parseSubExpr(line, false, null, value);
    }

    private @SubFunc ValueNode parseSubExpr(int line, boolean self, String name, ValueNode node) {
        while (true) {
            if (outOfBounds(0)) break;
            line = line();

            if (match(DIVIDER, "(")) {
                if (self) {
                    return new RParserError("Using self as function call", fileName, line).raise();
                }
                if (name == null) {
                    return new RParserError("You can't call a function here", fileName, line).raise();
                }
                var args = parseParamsCall();

                if (node instanceof DirectVariableReferenceNode) {
                    node = new FunctionCallNode(fileName, line, name, args);
                    continue;
                }

                return new RParserError("Invalid parenthesis", fileName, line).raise();
            }

            if (matchAndConsume(DIVIDER, "[")) {
                if (self) {
                    return new RParserError("Using self as array access", fileName, line).raise();
                }

                node = parseClosingArrayOperation(line, node);
                continue;
            }

            if (matchAndConsume(OPERATOR, "@")) {
                if (matchAndConsume(OPERATOR, "=")) {
                    ValueNode value = parseValue();
                    node = new DereferenceAssignNode(fileName, line, node, value);
                    continue;
                }

                if (!(node instanceof VariableReference vr)) {
                    return new RParserError("Expected variable reference for dereference operator", fileName, line).raise();
                }

                node = new DereferenceNode(fileName, line, vr);
                continue;
            }

            if (matchAndConsume(OPERATOR, ".")) {
                String fieldName = identifier();
                if (!(node instanceof VariableReference vr)) {
                    return new RParserError("Expected reference for struct access", fileName, line).raise();
                }

                if (!match(DIVIDER, "(")) {
                    node = new StructFieldAccessNode(fileName, line, vr, fieldName);
                    continue;
                }

                var args = parseParamsCall();

                node = new StructFunctionCallNode(fileName, line, node, fieldName, args);
                continue;
            }

            if (matchAndConsume(OPERATOR, "::")) {
                if (self) return new RParserError("Self for namespace is not allowed", fileName, line).raise();

                StringBuilder ns = new StringBuilder(name);
                String fieldName = identifier();
                while (matchAndConsume(OPERATOR, "::")) {
                    ns.append("::").append(fieldName);
                    fieldName = identifier();
                }

                if (match(OPERATOR, "<")) {
                    int preGeneric = tokenIndex;
                    consume();

                    List<TypeRef> genTypes = new ArrayList<>();
                    boolean validGeneric = true;

                    if (!match(OPERATOR, ">")) {
                        Optional<TypeRef> first = parseOptionalType();
                        if (first.isPresent()) {
                            genTypes.add(first.get());
                            while (matchAndConsume(DIVIDER, ",")) {
                                Optional<TypeRef> t = parseOptionalType();
                                if (t.isEmpty()) {
                                    validGeneric = false;
                                    break;
                                }
                                genTypes.add(t.get());
                            }
                        } else {
                            validGeneric = false;
                        }
                    }

                    if (validGeneric && consumeGenericClose() && match(DIVIDER, "(")) {
                        var params = parseParamsCall();
                        var inner = new GenericFunctionCallNode(fileName, line, fieldName, genTypes, params);

                        node = new NamespaceCallNode(fileName, line, ns.toString(), inner);
                        continue;
                    }


                    tokenIndex = preGeneric;
                }

                if (!match(DIVIDER, "(")) {
                    node = new NamespaceCallNode(fileName, line, ns.toString(), new DirectVariableReferenceNode(fileName, line, fieldName));
                    continue;
                }

                var args = parseParamsCall();

                node = new NamespaceCallNode(fileName, line, ns.toString(), new FunctionCallNode(fileName, line, fieldName, args));
                continue;
            }

            if (matchAndConsume(OPERATOR, "<")) {
                List<TypeRef> genTypes = new ArrayList<>();

                if (!match(OPERATOR, ">")) {
                    Optional<TypeRef> type = parseOptionalType();
                    if (type.isPresent()) {
                        genTypes.add(type.get());
                        while (matchAndConsume(DIVIDER, ",")) {
                            genTypes.add(parseType(false));
                        }
                    } else {
                        tokenIndex--;
                        break;
                    }
                }

                if (!consumeGenericClose()) {
                    return new RParserError("Expected '>' for generic function declaration", fileName, line).raise();
                }

                var params = parseParamsCall();

                node = new GenericFunctionCallNode(fileName, line, name, genTypes, params);
                break;
            }

            break;
        }

        if (matchAndConsume(KEYWORD, "is")) {
            if (matchAndConsume(OPERATOR, "not")) {
                if (match(KEYWORD, "null")) {
                    return parseIsNull(node, true);
                }
                TypeRef type = parseType(false);
                return new BinaryExpressionNode(line, fileName, new IsNode(fileName, line, node, type), EqualsBO.INSTANCE, new BooleanNode(fileName, line, false));
            }
            if (match(KEYWORD, "null")) {
                return parseIsNull(node, false);
            }

            TypeRef type = parseType(false);
            return new IsNode(fileName, line, node, type);
        }

        if (match(OPERATOR, ":")) {
            int preIndex = tokenIndex;
            consume();

            boolean mut = matchAndConsume(KEYWORD, "mut");
            Optional<TypeRef> t = parseOptionalType();

            tokenIndex = preIndex;
            if (t.isPresent() || mut) {
                if (!(node instanceof VariableReference vr)) {
                    return new RParserError("Expected reference for assignment", fileName, line).raise();
                }
                return parseVariableAssignment(line, vr);
            }
        } else if (match(OPERATOR, "=")) {
            if (!(node instanceof VariableReference vr)) {
                return new RParserError("Expected reference for assignment", fileName, line).raise();
            }
            return parseVariableAssignment(line, vr);
        }

        if (match(OPERATOR)) {
            String opSymbol = current().value();

            if (BinaryOperators.getBySymbol(opSymbol) != null)
                return node;

            if (opSymbol.equals("++")) {
                consume();
                if (!(node instanceof VariableReference r)) {
                    return new RParserError("Expected variable reference for post increment operator", fileName, line).raise();
                }
                return new IncDecExpressionNode(fileName, line, IncDecExpressionNode.IncDecOperator.INCREMENT, IncDecExpressionNode.IncDecPosition.POSTFIX, r);
            } else if (opSymbol.equals("--")) {
                consume();
                if (!(node instanceof VariableReference r)) {
                    return new RParserError("Expected variable reference for post decrement operator", fileName, line).raise();
                }
                return new IncDecExpressionNode(fileName, line, IncDecExpressionNode.IncDecOperator.DECREMENT, IncDecExpressionNode.IncDecPosition.POSTFIX, r);
            }

            String opAssignSymbol = opSymbol.substring(0, opSymbol.length() - 1);

            var opAssign = BinaryOperators.getBySymbol(opAssignSymbol);

            if (opAssign == null) return node;

            if (!(node instanceof VariableReference leftRef)) {
                return new RParserError("Expected variable reference for assignment operation", fileName, line).raise();
            }

            consume();

            ValueNode value = new BinaryExpressionNode(line, fileName, node, opAssign, parseValue());

            return new VariableDeclarationNode(fileName, line, leftRef, false, null, value);
        }

        return node;
    }

    private @SubFunc ValueNode parseClosingArrayOperation(int line, ValueNode node) {
        ValueNode index = parseValue();
        if (!matchAndConsume(DIVIDER, "]")) {
            return new RParserError("Expected ']'", fileName, line).raise();
        }

        if (matchAndConsume(OPERATOR, "=")) {
            ValueNode value = parseValue();
            return new ArraySetNode(fileName, line, node, index, value);
        } else {
            return new ArrayAccessNode(fileName, line, node, index);
        }
    }

    private @SubFunc ValueNode parseTernaryOperator(ValueNode thenExpr) {
        int line = line();

        ValueNode condition = parseValue();

        if (!matchAndConsume(KEYWORD, "else")) {
            return new RParserError("Expected 'else' for ternary operator", fileName, line).raise();
        }

        ValueNode elseExpr = parseValue();

        return new TernaryOperatorNode(fileName, line, condition, thenExpr, elseExpr);
    }

    private @SubFunc ValueNode parseAsyncKeyword() {
        int line = line();

        TypeRef returnType;

        if (matchAndConsume(DIVIDER, "(")) {
            returnType = parseType(false);
            if (!matchAndConsume(DIVIDER, ")")) {
                return new RParserError("Expected ')' for async function declaration", fileName, line).raise();
            }
        } else {
            returnType = BuiltinTypes.NONE.getType();
        }

        if (!matchAndConsume(OPERATOR, ":"))
            return new RParserError("Expected ':' for async declaration", fileName, line).raise();

        if (!match(NEWLINE)) new RParserError("Expected newline after async declaration", fileName, line).raise();

        consume();

        BlockNode block = parseBlock();

        return new AsyncDeclarationNode(fileName, line, returnType, block);
    }

    private @SubFunc ASTNode parseGenericKeyword() {
        int line = line();

        if (matchAndConsume(KEYWORD, "func")) {
            return parseGenericFunc(line);
        } else if (matchAndConsume(KEYWORD, "struct")) {
            return parseGenericStruct(line);
        } else if (matchAndConsume(KEYWORD, "trait")) {
            return parseTraitKeyword(true);
        }

        return new RParserError("Expected 'func', 'struct' or 'trait' after 'generic'", fileName, line).raise();
    }

    private @SubFunc ASTNode parseGenericFunc(int line) {
        String name = identifier();
        var typeParameters = parseTypeParameters();

        List<String> old = currentGenericTypes;
        currentGenericTypes = new ArrayList<>(typeParameters.stream().map(TypeParameter::name).toList());

        var params = parseParamsDeclare(true);
        TypeRef returnType = matchAndConsume(OPERATOR, "->") ? parseType(true) : BuiltinTypes.NONE.getType();

        boolean inline = matchAndConsume(KEYWORD, "inline");

        if (!matchAndConsume(OPERATOR, ":")) {
            return new RParserError("Expected ':' for function declaration", fileName, line).raise();
        }

        BlockNode block = parseBlock();

        currentGenericTypes = old;

        return new GenFunctionDeclarationNode(fileName, line, name, typeParameters, params, returnType, inline, block);
    }

    private @SubFunc ASTNode parseGenericStruct(int line) {
        String name = identifier();

        var typeParameters = parseTypeParameters();

        List<String> old = currentGenericTypes;
        currentGenericTypes = new ArrayList<>(typeParameters.stream().map(TypeParameter::name).toList());
        List<TraitRef> inherited = parseInherits();
        currentGenericTypes = old;

        if (!matchAndConsume(OPERATOR, ":")) {
            return new RParserError("Expected ':' for struct declaration", fileName, line).raise();
        }

        if (!match(NEWLINE)) {
            return new RParserError("Expected newline after struct declaration", fileName, line).raise();
        }
        consume();

        if (!match(INDENT)) {
            return new RParserError("Expected indent for struct field declaration", fileName, line).raise();
        }
        consume();

        List<RStructField> fields = new ArrayList<>();
        List<TypeRef> fieldTypes = new ArrayList<>();

        while (!match(EOF)) {
            removeNewlines();

            if (match(DEDENT)) {
                consume();
                break;
            }

            String fieldName = identifier();

            if (!matchAndConsume(OPERATOR, ":")) {
                return new RParserError("Expected ':' for struct field declaration", fileName, line).raise();
            }

            boolean mutable = matchAndConsume(KEYWORD, "mut");

            TypeRef fieldType = parseType(true);

            fields.add(new RStructField(fieldName, mutable, fieldType));
            fieldTypes.add(fieldType);
        }

        GenStructType type = new GenStructType(typeParameters, name, fieldTypes);

        addType(name, type);

        return new GenStructDeclarationNode(fileName, line, name, inherited, type, fields);
    }

    private @SubFunc ValueNode parseArrayCreation(TypeRef type) {
        int line = line();
        if (!matchAndConsume(DIVIDER, "("))
            return new RParserError("Expected '(' for array creation", fileName, line()).raise();

        ValueNode size = parseValue();

        if (!matchAndConsume(DIVIDER, ")"))
            return new RParserError("Expected ')' for array creation", fileName, line()).raise();

        return new ArrayCreationNode(fileName, line, type, size);
    }

    private @SubFunc ValueNode parseThisKeyword() {
        int line = line();

        ValueNode node = new DereferenceNode(fileName, line, new DirectVariableReferenceNode(fileName, line, "self"));

        node = parseSubExpr(line, false, null, node);

        return node;
    }

    private @SubFunc ValueNode parseGenStructInit(String name) {
        int line = line();

        List<TypeRef> genericTypes = new ArrayList<>();
        if (!matchAndConsume(OPERATOR, ">")) {
            do {
                genericTypes.add(parseType(false));
            } while (matchAndConsume(DIVIDER, ","));
            if (!consumeGenericClose()) {
                return new RParserError("Expected '>' for generic struct initialization", fileName, line).raise();
            }
        }

        if (!matchAndConsume(DIVIDER, "(")) {
            return new RParserError("Expected '(' for parameters call", fileName, line()).raise();
        }

        if (matchAndConsume(DIVIDER, ")")) {
            return new GenStructInitNode(fileName, line, name, genericTypes, List.of());
        }

        List<RParamValue> args = parseRParamValues();

        if (!matchAndConsume(DIVIDER, ")")) {
            return new RParserError("Expected ')' for parameters call", fileName, line()).raise();
        }

        return new GenStructInitNode(fileName, line, name, genericTypes, args);
    }

    private @SubFunc List<RParamValue> parseRParamValues() {
        List<RParamValue> args = new ArrayList<>();

        do {
            String paramName;
            if (match(IDENTIFIER) && next().matches(OPERATOR, "=")) {
                paramName = identifier();
                consume();
            } else {
                paramName = null;
            }
            args.add(new RParamValue(paramName, parseValue()));
        } while (matchAndConsume(DIVIDER, ","));

        return args;
    }

    private @SubFunc ASTNode parseGenericImpl(final int line, final GenStructType type) {
        var typeParameters = parseTypeParameters();

        if (typeParameters.size() != type.getGenericTypes().size()) {
            return new RParserError("Expected " + type.getGenericTypes().size() + " generic parameters but got " + typeParameters.size(), fileName, line).raise();
        }

        if (!matchAndConsume(OPERATOR, ":")) {
            return new RParserError("Expected ':' for generic impl declaration", fileName, line).raise();
        }

        removeNewlines();

        if (!match(INDENT)) {
            return new RParserError("Expected indented block", fileName, line()).raise();
        }

        consume();

        var typeParamsStr = typeParameters.stream().map(TypeParameter::name).toList();
        List<String> old = currentGenericTypes;
        currentGenericTypes = new ArrayList<>(typeParamsStr);

        List<ASTNode> statements = new ArrayList<>();

        while (!match(EOF) && !match(DEDENT)) {
            removeNewlines();

            if (match(EOF) || match(DEDENT)) break;

            ASTNode n = matchAndConsume(KEYWORD, "init") ? parseGenConstructor(line, typeParamsStr) : parseStatement();
            if (n == null) break;
            statements.add(n);
        }

        currentGenericTypes = old;

        if (!match(EOF)) {
            if (match(DEDENT)) {
                consume();
            } else {
                return new RParserError("Expected dedent to close block", fileName, line()).raise();
            }
        }

        BlockNode destructor = null;

        var iterator = statements.iterator();
        List<RConstructor> constructors = new ArrayList<>();
        while (iterator.hasNext()) {
            var next = iterator.next();
            if (next.getClass().getSimpleName().contains("FunctionDeclarationNode")) continue;
            else if (next instanceof DestructorNode dn) {
                iterator.remove();
                if (destructor != null) {
                    return new RParserError("Destructor already declared", fileName, line).raise();
                }
                destructor = dn.getBlock();
                continue;
            }

            if (!(next instanceof ConstructorDeclarationNode cdn)) {
                return new RImplNotFunctionError(fileName, next.getLine()).raise();
            }

            iterator.remove();
            String constructorName = "constructor." + constructors.size();
            constructors.add(new RConstructor(constructorName, cdn.getParameters(), cdn.getBlock()));
        }

        return new GenStructImplNode(fileName, line, type, typeParameters, constructors, statements, destructor);
    }

    private @SubFunc ASTNode parseGenConstructor(final int line, final List<String> implGenerics) {
        var params = parseParamsDeclare(true);

        for (final FunctionParameter param : params) {
            TypeRef t = param.type();
            while (true) {
                if (t instanceof PointerType ptr) {
                    t = ptr.getInner();
                    continue;
                }
                if (t instanceof ArrayType arr) {
                    t = arr.getInner();
                    continue;
                }
                if (!(t instanceof GenericType gen)) break;

                if (implGenerics.contains(gen.name())) break;

                return new RParserError("Unknown generic type: " + gen.name(), fileName, line).raise();
            }
        }

        if (!matchAndConsume(OPERATOR, ":")) {
            new RParserError("Expected ':' for function declaration", fileName, line()).raise();
        }

        BlockNode block = parseBlock();
        return new ConstructorDeclarationNode(fileName, line, params, block);
    }

    private @SubFunc ASTNode parseMatchKeyword() {
        int line = line();

        ValueNode value = parseValue();

        if (!matchAndConsume(OPERATOR, ":")) {
            return new RParserError("Expected ':' for match declaration", fileName, line).raise();
        }

        removeNewlines();

        if (!match(INDENT)) {
            return new RParserError("Expected indented block", fileName, line()).raise();
        }

        consume();

        List<MatchNode.MatchCase> cases = new ArrayList<>();
        boolean def = false;

        while (!match(EOF) && !match(DEDENT)) {
            removeNewlines();

            if (match(EOF) || match(DEDENT)) break;
            if (def)
                return new RParserError("Match cases cannot be declared after default case", fileName, line()).raise();

            var mc = parseMatchCase();
            if (mc.isDefault()) def = true;
            cases.add(mc);
        }

        if (!match(EOF)) {
            if (match(DEDENT)) {
                consume();
            } else {
                return new RParserError("Expected dedent to close block", fileName, line()).raise();
            }
        }

        return new MatchNode(fileName, line, value, cases);
    }

    private @SubFunc MatchNode.MatchCase parseMatchCase() {
        int line = line();

        List<ValueNode> values;
        if (matchAndConsume(OPERATOR, "_")) {
            values = null;
        } else {
            values = new ArrayList<>();
            do {
                values.add(parseValue());
            } while (matchAndConsume(DIVIDER, ","));
        }

        if (!matchAndConsume(OPERATOR, ":")) {
            return new RParserError("Expected ':' for match case declaration", fileName, line).raise();
        }

        BlockNode b = parseBlock();

        return new MatchNode.MatchCase(values, b);
    }

    private @SubFunc LambdaDeclarationNode parseLambdaKeyword() {
        int line = line();
        var params = parseParamsDeclare(false);

        if (!matchAndConsume(OPERATOR, "=")) {
            return new RParserError("Expected '=' for lambda declaration", fileName, line).raise();
        }

        ValueNode value = parseValue();

        return new LambdaDeclarationNode(fileName, line, params, value);
    }

    private @SubFunc NamespaceDeclarationNode parseNamespaceKeyword() {
        int line = line();
        String name = identifier();
        if (!matchAndConsume(OPERATOR, ":"))
            return new RParserError("Expected ':' for namespace declaration", fileName, line).raise();

        BlockNode block = parseBlock();
        return new NamespaceDeclarationNode(fileName, line, name, block);
    }

    private @SubFunc ASTNode parseTypeKeyword() {
        int line = line();
        String name = identifier();
        if (!matchAndConsume(OPERATOR, "=")) {
            return new RParserError("Expected '=' for type declaration", fileName, line).raise();
        }
        TypeRef type = parseType(false);

        addType(name, type);

        return parseStatement();
    }

    private @SubFunc EnumDeclarationNode parseEnumKeyword() {
        int line = line();
        String name = identifier();

        if (!matchAndConsume(OPERATOR, ":")) {
            return new RParserError("Expected ':' for enum declaration", fileName, line).raise();
        }

        if (!match(NEWLINE)) {
            return new RParserError("Expected newline after enum declaration", fileName, line).raise();
        }
        consume();

        if (!match(INDENT)) {
            return new RParserError("Expected indented enum body", fileName, line).raise();
        }
        consume();

        Map<String, ValueNode> fields = new LinkedHashMap<>();
        Boolean withValues = null;

        int idx = 0;
        boolean addedType = false;

        while (!match(EOF) && !match(DEDENT)) {
            removeNewlines();

            if (match(EOF) || match(DEDENT)) {
                break;
            }

            int fieldLine = line();
            String fieldName = identifier();

            ValueNode value = null;

            if (matchAndConsume(OPERATOR, "=")) {
                value = parseValue();
            }

            if (withValues == null) {
                withValues = value != null;
            } else if (withValues == (value == null)) {
                return new RParserError("Either all enum fields must have values, or none of them may have values", fileName, fieldLine).raise();
            }

            if (value == null) {
                value = new NumberNode(fileName, line, String.valueOf(idx));
                idx++;
            }

            if (!addedType) {
                addedType = true;
                addType(fieldName, value.getType());
            }

            fields.put(fieldName, value);
        }

        if (match(DEDENT)) {
            consume();
        } else if (!match(EOF)) {
            return new RParserError("Expected dedent to close enum declaration", fileName, line).raise();
        }

        return new EnumDeclarationNode(fileName, line, name, fields);
    }

    private @SubFunc ASTNode parseExternKeyword() {
        if (matchAndConsume(KEYWORD, "func")) return parseFuncKeyword(true);
        return parseExtern(false);
    }

    private @SubFunc NativeCPPNode parseExtern(boolean isNative) {
        int line = line();
        String ncn = isNative ? "Native CPP" : "extern";

        if (!matchAndConsume(DIVIDER, "("))
            return new RParserError("Expected '(' for " + ncn + " declaration", fileName, line).raise();

        if (!match(STRING))
            return new RParserError("Expected a string for file name in " + ncn + " declaration", fileName, line).raise();

        String name = consume().value();

        if (!matchAndConsume(DIVIDER, ")"))
            return new RParserError("Expected ')' for " + ncn + " declaration", fileName, line).raise();

        if (matchAndConsume(KEYWORD, "_Builtin")) {
            return new NativeCPPNode(fileName, line, isNative, name, List.of());
        }

        List<RFunction> functions = new ArrayList<>();
        do {
            TypeRef type = parseType(false);
            String funcName = identifier();
            var params = parseParamsDeclare(false);

            functions.add(new RDefFunction(funcName, funcName, type, params));
        } while (matchAndConsume(OPERATOR, "and"));

        return new NativeCPPNode(fileName, line, isNative, name, functions);
    }

    private @SubFunc ASTNode parseTraitKeyword(boolean generic) {
        int line = line();
        String name = identifier();

        List<String> typeParameters = new ArrayList<>();
        if (generic) {
            if (!matchAndConsume(OPERATOR, "<")) {
                return new RParserError("Expected '<' for generic trait declaration", fileName, line).raise();
            }
            do {
                typeParameters.add(identifier());
            } while (matchAndConsume(DIVIDER, ","));

            if (!matchAndConsume(OPERATOR, ">")) {
                return new RParserError("Expected '>' for generic trait declaration", fileName, line).raise();
            }
        }

        List<String> old = currentGenericTypes;
        currentGenericTypes = new ArrayList<>(typeParameters);

        List<TraitRef> inheritedTraits = parseInherits();

        if (!matchAndConsume(OPERATOR, ":")) {
            return new RParserError("Expected ':' for trait declaration", fileName, line).raise();
        }

        if (!match(NEWLINE)) {
            return new RParserError("Expected newline after trait declaration", fileName, line).raise();
        }
        consume();

        if (!match(INDENT)) {
            return new RParserError("Expected indented trait body", fileName, line).raise();
        }
        consume();

        Map<String, TraitFunction> functions = new LinkedHashMap<>();

        while (!match(EOF) && !match(DEDENT)) {
            removeNewlines();

            if (match(EOF) || match(DEDENT)) {
                break;
            }

            if (!matchAndConsume(KEYWORD, "func")) {
                return new RParserError("Expected 'func' for trait declaration", fileName, line).raise();
            }

            String fname = identifier();

            List<FunctionParameter> params = parseParamsDeclare(false);

            TypeRef returnType = matchAndConsume(OPERATOR, "->") ? parseTraitReturnType() : BuiltinTypes.NONE.getType();

            if (functions.containsKey(fname)) {
                return new RParserError("Duplicate trait function: " + fname, fileName, line).raise();
            }

            functions.put(fname, new TraitFunction(fname, params, returnType));
        }

        if (match(DEDENT)) {
            consume();
        } else if (!match(EOF)) {
            return new RParserError("Expected dedent to close enum declaration", fileName, line).raise();
        }

        currentGenericTypes = old;

        addType(name, generic ? new GenTraitType(name, typeParameters.size()) : new TraitType(name, functions));

        return new TraitDeclarationNode(fileName, line, name, typeParameters, inheritedTraits, functions);
    }

    private @SubFunc ASTNode parseCopyKeyword() {
        int line = line();
        if (!matchAndConsume(DIVIDER, "("))
            return new RParserError("Expected '(' for copy expression", fileName, line()).raise();

        ValueNode value = parseValue();

        if (!matchAndConsume(DIVIDER, ")"))
            return new RParserError("Expected ')' for copy expression", fileName, line()).raise();
        return new CopyNode(fileName, line, value);
    }

    private @SubFunc ASTNode parseDeleteKeyword() {
        int line = line();

        if (matchAndConsume(OPERATOR, ":")) {
            return new DestructorNode(fileName, line, parseBlock());
        }

        ValueNode value = parseValue();

        if (!(value instanceof VariableReference ref)) {
            return new RParserError("Expected variable reference for delete", fileName, line).raise();
        }

        return new DeleteNode(fileName, line, ref);
    }

    private @SubFunc ZeroInitializerNode parseZeroKeyword() {
        int line = line();

        return new ZeroInitializerNode(fileName, line, parseOptionalType().orElse(null));
    }

    private @SubFunc ASTNode parseLabelKeyword() {
        int line = line();
        String name = identifier();

        if (!matchAndConsume(OPERATOR, ":")) {
            return new RParserError("Expected ':' for label declaration", fileName, line).raise();
        }

        if (!match(NEWLINE)) {
            return new RParserError("Expected newline for label declaration", fileName, line).raise();
        }
        consume();

        return new LabelNode(fileName, line, name, parseBlock());
    }

    /*
    general utils
     */

    /** A trait signature is the one place where a generic trait can be written as a type. */
    private @SubFunc TypeRef parseTraitReturnType() {
        if (!match(IDENTIFIER) || !(typeMap.get(current().value()) instanceof GenTraitType trait)) {
            return parseType(false);
        }

        consume();
        if (!matchAndConsume(OPERATOR, "<")) {
            return new RParserError("Expected type arguments for trait " + trait.name(), fileName, line()).raise();
        }

        List<TypeRef> args = new ArrayList<>();
        do {
            args.add(parseType(false));
        } while (matchAndConsume(DIVIDER, ","));

        if (!consumeGenericClose())
            return new RParserError("Expected '>' for generic trait", fileName, line()).raise();

        if (args.size() != trait.arity()) {
            return new RParserError("Expected " + trait.arity() + " type arguments but got " + args.size(), fileName, line()).raise();
        }

        return new AppliedTraitType(trait.name(), args);
    }

    private @SubFunc List<TypeParameter> parseTypeParameters() {
        int line = line();
        List<TypeParameter> typeParameters = new ArrayList<>();

        if (!matchAndConsume(OPERATOR, "<")) {
            return new RParserError("Expected '<' for generic struct declaration", fileName, line).raise();
        }

        if (!match(OPERATOR, ">")) {
            do {
                typeParameters.add(new TypeParameter(identifier(), matchAndConsume(KEYWORD, "inherits") ? identifier() : null));
            } while (matchAndConsume(DIVIDER, ","));
        }

        if (!consumeGenericClose()) {
            return new RParserError("Expected '>' for generic struct declaration", fileName, line).raise();
        }

        return typeParameters;
    }

    private @SubFunc Optional<TypeRef> parseOptionalType() {
        int line = line();
        int preType = tokenIndex;

        if (!match(IDENTIFIER) && !match(KEYWORD)) {
            return Optional.empty();
        }

        String typeName = consume().value();

        TypeRef type;

        switch (typeName) {
            case "ptr" -> type = parsePointerType(line, false);
            case "arr" -> type = parseArrayType(line, false);
            case "lambda" -> type = parseLambdaType(line, false);
            case "struct" -> {
                type = typeMap.get(identifier());

                if (!(type instanceof StructType || type instanceof GenStructType)) {
                    return new RParserError("Expected struct type", fileName, line()).raise();
                }
            }
            default -> {
                type = typeMap.get(typeName);

                if (type == null) {
                    type = BuiltinTypes.getByName(typeName);

                    if (type == null) {
                        if (currentGenericTypes.contains(typeName)) {
                            return Optional.of(new GenericType(typeName));
                        }

                        tokenIndex = preType;
                        return Optional.empty();
                    }

                    addType(typeName, type);
                }
            }
        }

        if (type instanceof GenStructType gen && matchAndConsume(OPERATOR, "<")) {
            List<TypeRef> genericTypes = new ArrayList<>();

            if (!match(OPERATOR, ">")) {
                do {
                    TypeRef genericType = parseType(false);
                    genericTypes.add(genericType);
                } while (matchAndConsume(DIVIDER, ","));
            }

            if (!consumeGenericClose())
                return new RParserError("Expected '>' for generic type", fileName, line()).raise();

            if (gen.getGenericTypes().size() != genericTypes.size()) {
                return new RParserError(
                        "Expected " + gen.getGenericTypes().size()
                                + " generic arguments but got " + genericTypes.size(),
                        fileName,
                        line
                ).raise();
            }

            type = new AppliedGenStructType(gen, genericTypes);
        }

        return Optional.of(type);
    }

    private boolean consumeGenericClose() {
        if (match(OPERATOR, ">")) {
            consume();
            return true;
        }

        if (match(OPERATOR, ">>") || match(OPERATOR, ">>>")) {
            Token token = current();
            String remaining = token.value().substring(1);
            Token[] updated = new Token[tokens.length + 1];
            System.arraycopy(tokens, 0, updated, 0, tokenIndex);
            updated[tokenIndex] = new Token(OPERATOR, ">", token.line());
            updated[tokenIndex + 1] = new Token(OPERATOR, remaining, token.line());
            System.arraycopy(tokens, tokenIndex + 1, updated, tokenIndex + 2, tokens.length - tokenIndex - 1);
            tokens = updated;
            consume();
            return true;
        }

        return false;
    }

    private @SubFunc TypeRef parseType0(final boolean generics) {
        if (!match(IDENTIFIER) && !match(KEYWORD)) {
            return new RParserError("Expected type name", fileName, line()).raise();
        }

        int line = line();

        String typeName = consume().value();

        switch (typeName) {
            case "ptr" -> {
                return parsePointerType(line, generics);
            }
            case "arr" -> {
                return parseArrayType(line, generics);
            }
            case "struct" -> {
                var type = typeMap.get(identifier());
                if (!(type instanceof StructType)) {
                    return new RParserError("Expected struct type", fileName, line()).raise();
                }
                return type;
            }
            case "lambda" -> {
                return parseLambdaType(line, generics);
            }
        }

        if (typeMap.containsKey(typeName)) {
            return typeMap.get(typeName);
        }

        TypeRef type = BuiltinTypes.getByName(typeName);

        if (type == null) {
            if (currentGenericTypes.contains(typeName) || generics) {
                return new GenericType(typeName);
            }
            return new RParserError("Unknown type: " + typeName, fileName, line).raise();
        }

        addType(typeName, type);

        return type;
    }

    private @SubFunc TypeRef parseType(final boolean generics) {
        TypeRef t = parseType0(generics);

        if (t instanceof GenTraitType trait) {
            return new RParserError("Generic trait " + trait.name() + " can only be used after 'inherits' or as a trait return type", fileName, line()).raise();
        }

        if (t instanceof GenStructType gen) {
            if (!matchAndConsume(OPERATOR, "<")) return t;

            List<TypeRef> genericTypes = new ArrayList<>();

            if (!match(OPERATOR, ">")) {
                do {
                    genericTypes.add(parseType(generics));
                } while (matchAndConsume(DIVIDER, ","));
            }

            if (!consumeGenericClose())
                return new RParserError("Expected '>' for generic type", fileName, line()).raise();

            if (gen.getGenericTypes().size() != genericTypes.size()) {
                return new RParserError("Expected " + gen.getGenericTypes().size() + " generic arguments but got " + genericTypes.size(), fileName, line()).raise();
            }

            return new AppliedGenStructType(gen, genericTypes);
        }

        return t;
    }

    private @SubFunc TypeRef parsePointerType(int line, boolean generics) {
        if (!matchAndConsume(OPERATOR, "->"))
            return new RParserError("Expected \"->\" for pointer type declaration", fileName, line).raise();

        TypeRef inner = parseType(generics);
        if (inner == BuiltinTypes.NONE.getType())
            return new RParserError("You can't declare a void pointer, please use 'anyptr' instead", fileName, line).raise();
        return new PointerType(inner);
    }

    private @SubFunc TypeRef parseArrayType(int line, boolean generics) {
        if (!matchAndConsume(OPERATOR, "->")) {
            return new RParserError("Expected \"->\" for array type declaration", fileName, line).raise();
        }

        TypeRef inner = parseType(generics);

        if (inner == BuiltinTypes.NONE.getType()) {
            return new RArrayTypeIsNoneError(fileName, line).raise();
        }

        return new ArrayType(ArrayType.UNKNOWN_SIZE, inner);
    }

    private @SubFunc TypeRef parseLambdaType(int line, boolean generics) {
        if (!matchAndConsume(DIVIDER, "("))
            return new RParserError("Expected '(' for lambda type declaration", fileName, line).raise();
        List<TypeRef> params = new ArrayList<>();
        if (!matchAndConsume(DIVIDER, ")")) {
            do {
                params.add(parseType(generics));
            } while (matchAndConsume(DIVIDER, ","));

            if (!matchAndConsume(DIVIDER, ")"))
                return new RParserError("Expected ')' for lambda type declaration", fileName, line).raise();
        }

        if (!matchAndConsume(OPERATOR, "->"))
            return new RParserError("Expected \"->\" for lambda type declaration", fileName, line).raise();

        TypeRef inner = parseType(generics);
        return new LambdaType(params, inner);
    }

    private @SubFunc List<FunctionParameter> parseParamsDeclare(final boolean generics) {
        if (!matchAndConsume(DIVIDER, "(")) {
            return new RParserError("Expected '(' for parameters declaration", fileName, line()).raise();
        }

        if (matchAndConsume(DIVIDER, ")")) {
            return new ArrayList<>();
        }

        List<FunctionParameter> params = new ArrayList<>();

        do {
            String name = identifier();
            if (!matchAndConsume(OPERATOR, ":")) {
                return new RParserError("Expected ':' for parameters type declaration", fileName, line()).raise();
            }

            boolean mutable = matchAndConsume(KEYWORD, "mut");

            TypeRef type = parseType(generics);

            if (type instanceof RangeType) {
                return new RRangeTypeError(fileName, line()).raise();
            }

            var param = new FunctionParameter(name, mutable, type);

            params.add(param);
        } while (matchAndConsume(DIVIDER, ","));

        if (!matchAndConsume(DIVIDER, ")")) {
            return new RParserError("Expected ')' for parameters declaration", fileName, line()).raise();
        }

        return params;
    }

    private @SubFunc List<ValueNode> parseParamsCall() {
        if (!matchAndConsume(DIVIDER, "(")) {
            return new RParserError("Expected '(' for parameters call", fileName, line()).raise();
        }

        if (matchAndConsume(DIVIDER, ")")) {
            return List.of();
        }

        List<ValueNode> args = new ArrayList<>();

        do {
            args.add(parseValue());
        } while (matchAndConsume(DIVIDER, ","));

        if (!matchAndConsume(DIVIDER, ")")) {
            return new RParserError("Expected ')' for parameters call", fileName, line()).raise();
        }

        return args;
    }

    private ValueNode parseArrayDeclaration() {
        int line = line();
        List<ValueNode> values = new ArrayList<>();

        if (matchAndConsume(DIVIDER, "]")) return new ArrayNode(fileName, line, List.of());

        do {
            values.add(parseValue());
        } while (matchAndConsume(DIVIDER, ","));

        if (!matchAndConsume(DIVIDER, "]"))
            return new RParserError("Expected ']' for array declaration", fileName, line()).raise();

        return new ArrayNode(fileName, line, values);
    }

    /*
       token util functions
     */

    private void removeNewlines() {
        while (match(NEWLINE)) consume();
    }

    private Token next() {
        checkTokenIndex(1);
        return tokens[tokenIndex + 1];
    }

    private String identifier() {
        if (!match(IDENTIFIER)) {
            return new RParserError("Expected identifier", fileName, line()).raise();
        }

        return consume().value();
    }

    private boolean outOfBounds(int add) {
        return tokens.length <= tokenIndex + add || tokens[tokenIndex + add].type() == EOF;
    }

    private void checkTokenIndex(int add) {
        if (!outOfBounds(add)) {
            return;
        }

        new RParserError("Unexpected end of file", fileName, previous().line()).raise();
    }

    private Token consume() {
        checkTokenIndex(0);
        return tokens[tokenIndex++];
    }

    private Token current() {
        checkTokenIndex(0);
        return tokens[tokenIndex];
    }

    private int line() {
        if (outOfBounds(0)) return tokens[tokenIndex - 1].line();
        return current().line();
    }

    private Token previous() {
        checkTokenIndex(-1);
        return tokens[tokenIndex - 1];
    }

    private boolean match(TokenType type) {
        if (outOfBounds(0)) return type == EOF;
        return current().matches(type);
    }

    private boolean match(TokenType type, String value) {

        if (outOfBounds(0)) return false;
        return current().matches(type, value);
    }

    private boolean matchAndConsume(TokenType type, String value) {
        if (match(type, value)) {
            consume();
            return true;
        }

        return false;
    }

    private String parseOptionalVariableName() {
        if (matchAndConsume(OPERATOR, "_")) {
            return "IgnoredVariableName " + IgnoredVariableCount++;
        }
        return identifier();
    }

    /*
    external utilities
     */

    private TypeRef collectType(final boolean generics) {
        if (!match(IDENTIFIER) && !match(KEYWORD)) {
            return null;
        }

        int line = line();
        String typeName = consume().value();

        switch (typeName) {
            case "ptr" -> {
                return collectPointerType(line ,generics);
            }
            case "arr" -> {
                return collectArrayType(line, generics);
            }
            case "lambda" -> {
                return collectLambdaType(line, generics);
            }
            case "struct" -> {
                String name = identifier();
                TypeRef type = typeMap.get(name);
                return type != null ? type : new UndefinedType(name, line, fileName);
            }
        }

        if (typeMap.containsKey(typeName)) {
            return typeMap.get(typeName);
        }

        TypeRef builtin = BuiltinTypes.getByName(typeName);
        if (builtin != null) {
            return builtin;
        }

        if (currentGenericTypes.contains(typeName) || generics) {
            return new GenericType(typeName);
        }

        return new UndefinedType(typeName, line, fileName);
    }

    private TypeRef collectPointerType(int line, boolean generics) {
        if (!matchAndConsume(OPERATOR, "->")) return new RParserError("Expected '->' for pointer type", fileName, line).raise();
        return new PointerType(collectType(generics));
    }

    private TypeRef collectArrayType(int line, boolean generics) {
        if (!matchAndConsume(OPERATOR, "->")) return new RParserError("Expected '->' for array type", fileName, line).raise();
        return new ArrayType(ArrayType.UNKNOWN_SIZE, collectType(generics));
    }

    private TypeRef collectLambdaType(int line, boolean generics) {
        if (!matchAndConsume(DIVIDER, "("))
            return new RParserError("Expected '(' for lambda type declaration", fileName, line).raise();
        List<TypeRef> params = new ArrayList<>();
        if (!matchAndConsume(DIVIDER, ")")) {
            do {
                params.add(collectType(generics));
            } while (matchAndConsume(DIVIDER, ","));

            if (!matchAndConsume(DIVIDER, ")"))
                return new RParserError("Expected ')' for lambda type declaration", fileName, line).raise();
        }

        if (!matchAndConsume(OPERATOR, "->"))
            return new RParserError("Expected \"->\" for lambda type declaration", fileName, line).raise();

        TypeRef inner = collectType(generics);
        return new LambdaType(params, inner);
    }

    public void collectTypesOnly() {
        tokenIndex = 0;

        while (!match(EOF)) {
            removeNewlines();

            if (matchAndConsume(KEYWORD, "type")) {
                collectTypedef();
                continue;
            }

            if (matchAndConsume(KEYWORD, "generic")) {
                if (matchAndConsume(KEYWORD, "struct")) {
                    collectStructType(true);
                    continue;
                }
            }

            if (matchAndConsume(KEYWORD, "_Builtin")) {
                if (matchAndConsume(KEYWORD, "struct")) {
                    collectStructType(false);
                    continue;
                }
            }

            if (matchAndConsume(KEYWORD, "struct")) {
                collectStructType(false);
                continue;
            }

            if (matchAndConsume(KEYWORD, "using")) {
                collectUsingTypes();
                continue;
            }

            if (matchAndConsume(KEYWORD, "enum")) {
                collectEnumType();
                continue;
            }

            if (matchAndConsume(KEYWORD, "trait")) {
                collectTraitType();
                continue;
            }

            if (matchAndConsume(KEYWORD, "export")) {
                collectExportTypes();
                continue;
            }

            if (outOfBounds(0)) return;
            consume();
        }

        resolveTypes();
    }

    private @SuppressWarnings("unchecked") void resolveTypes() {
        final Map<String, TypeRef> resolved = new HashMap<>();

        final Function<String, TypeRef>[] resolver = new Function[1];

        resolver[0] = name -> {
            TypeRef cached = resolved.get(name);
            if (cached != null) {
                return cached;
            }

            TypeRef type = typeMap.get(name);
            if (type == null) {
                return null;
            }

            resolved.put(name, type);

            type.resolve(resolver[0]);

            return type;
        };

        for (String name : new ArrayList<>(typeMap.keySet())) {
            resolver[0].apply(name);
        }

        typeMap.clear();
        typeMap.putAll(resolved);
    }

    private void collectTypedef() {
        String name = identifier();
        if (!matchAndConsume(OPERATOR, "=")) {
            return;
        }
        TypeRef type = parseType(false);

        addType(name, type);
    }

    private void collectStructType(boolean generic) {
        if (!match(IDENTIFIER)) {
            return;
        }

        String name = consume().value();

        List<TypeParameter> generics = new ArrayList<>();

        if (generic) {
            generics = parseTypeParameters();
        }

        while (!match(OPERATOR, ":") && !match(EOF)) {
            consume();
        }

        if (!matchAndConsume(OPERATOR, ":")) {
            return;
        }

        removeNewlines();
        if (!match(INDENT)) {
            return;
        }
        consume();

        List<TypeRef> fieldTypes = new ArrayList<>();

        while (!match(DEDENT) && !match(EOF)) {
            removeNewlines();

            if (match(DEDENT) || outOfBounds(0)) break;

            if (!match(IDENTIFIER)) {
                consume();
                continue;
            }
            consume();

            if (!matchAndConsume(OPERATOR, ":")) {
                continue;
            }

            matchAndConsume(KEYWORD, "mut");

            TypeRef fieldType = collectType(generic);
            fieldTypes.add(fieldType);

            if (match(OPERATOR, "=")) {
                do {
                    consume();
                } while (!match(NEWLINE) && !match(DEDENT) && !match(EOF));
            }
        }

        if (match(DEDENT)) consume();

        TypeRef type = generic ? new GenStructType(generics, name, fieldTypes) : new StructType(name, fieldTypes);

        addType(name, type);
    }

    private void addType(String name, TypeRef type) {
        typeMap.putIfAbsent(name, type);
    }

    private void collectUsingTypes() {
        int line = line();
        StringBuilder name = new StringBuilder(identifier());

        while (matchAndConsume(OPERATOR, ".")) {
            name.append("/").append(identifier());
        }

        String pkg;

        if (matchAndConsume(OPERATOR, "in")) {
            if (matchAndConsume(KEYWORD, "self")) {
                pkg = "self";
            } else {
                pkg = consume().value();
            }
        } else {
            pkg = null;
        }

        loader.collectModuleTypes(fileName, line, fileName, name.toString(), pkg, typeMap).forEach(typeMap::putIfAbsent);
    }

    private void collectEnumType() {
        String enumName = identifier();

        if (!matchAndConsume(OPERATOR, ":")) {
            return;
        }

        removeNewlines();

        if (!match(INDENT)) {
            return;
        }
        consume();

        TypeRef valueType = null;

        while (!match(DEDENT) && !match(EOF)) {
            removeNewlines();

            if (match(DEDENT) || match(EOF)) {
                break;
            }

            identifier();

            if (matchAndConsume(OPERATOR, "=")) {
                ValueNode value = parseValue();

                if (value.getClass().getPackage().getName().contains("constants")) {
                    if (valueType == null) {
                        valueType = value.getType();
                    }
                }
            } else {
                if (valueType == null) {
                    valueType = BuiltinTypes.INT.getType();
                }
            }

            while (!match(NEWLINE) && !match(DEDENT) && !match(EOF)) {
                consume();
            }
        }

        if (match(DEDENT)) {
            consume();
        }

        if (valueType == null) {
            valueType = BuiltinTypes.INT.getType();
        }

        addType(enumName, valueType);
    }

    private void collectTraitType() {
        if (!match(IDENTIFIER)) {
            return;
        }

        String name = consume().value();

        if (matchAndConsume(OPERATOR, "<")) {
            int arity = 0;
            while (match(IDENTIFIER) || match(DIVIDER, ",")) {
                if (consume().value().equals(",")) continue;
                arity++;
            }
            addType(name, new GenTraitType(name, arity));
            return;
        }

        if (matchAndConsume(KEYWORD, "inherits")) {
            while (!match(OPERATOR, ":") && !match(NEWLINE) && !match(EOF)) {
                consume();
            }
        }

        if (!matchAndConsume(OPERATOR, ":")) {
            return;
        }

        removeNewlines();

        if (!match(INDENT)) {
            return;
        }
        consume();

        Map<String, TraitFunction> functions = new LinkedHashMap<>();

        while (!match(DEDENT) && !match(EOF)) {
            removeNewlines();

            if (match(DEDENT) || match(EOF)) {
                break;
            }

            if (!matchAndConsume(KEYWORD, "func")) {
                new RParserError("Expected 'func' in trait declaration", fileName, line()).raise();
            }

            if (!match(IDENTIFIER)) {
                continue;
            }

            String fname = consume().value();

            List<FunctionParameter> params = parseParamsDeclare(false);

            TypeRef returnType = matchAndConsume(OPERATOR, "->")
                    ? collectType(false)
                    : BuiltinTypes.NONE.getType();

            functions.putIfAbsent(fname, new TraitFunction(fname, params, returnType));

            while (!match(NEWLINE) && !match(DEDENT) && !match(EOF)) {
                consume();
            }
        }

        if (match(DEDENT)) {
            consume();
        }

        addType(name, new TraitType(name, functions));
    }

    private void collectExportTypes() {
        int line = line();
        String modName = identifier();
        loader.collectModuleTypes(fileName, line, fileName, modName, "self", typeMap)
                .forEach(typeMap::putIfAbsent);
    }
}
