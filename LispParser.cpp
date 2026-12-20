#include <cassert>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <ostream>
#include <stack>
#include <stdexcept>
#include <unordered_map>
#include <variant>
#include <vector>

constexpr int SUCCESS { 0 };
constexpr int FAILURE { 1 };

struct Token
{
    enum class Type
    {
        UNKNOWN,
        LPAREN,
        RPAREN,
        NUMBER,
        STRING,
        SYMBOL,
    };

    std::string lexeme_;
    Type type_ { Type::UNKNOWN };

    Token(const std::string_view lexeme, const Type type)
        : lexeme_(lexeme), type_(type)
    {}

    std::string ToString() const
    {
        static constexpr const char* const str_UNKNOWN { "UNKNOWN" };
        static constexpr const char* const str_LPAREN { "LPAREN" };
        static constexpr const char* const str_RPAREN { "RPAREN" };
        static constexpr const char* const str_NUMBER { "NUMBER" };
        static constexpr const char* const str_STRING { "STRING" };
        static constexpr const char* const str_SYMBOL { "SYMBOL" };

        std::string_view temp;
        switch (type_) {
            case Type::UNKNOWN:
                temp = str_UNKNOWN;
                break;
            case Type::LPAREN:
                temp = str_LPAREN;
                break;
            case Type::RPAREN:
                temp = str_RPAREN;
                break;
            case Type::NUMBER:
                temp = str_NUMBER;
                break;
            case Type::STRING:
                temp = str_STRING;
                break;
            case Type::SYMBOL:
                temp = str_SYMBOL;
                break;
        }

        constexpr std::size_t StrLenOfParenthesesAndSpaces { 5 };
        std::string result;
        result.reserve(lexeme_.size() + temp.size() + StrLenOfParenthesesAndSpaces);
        result += "( ";
        result += lexeme_;
        result += " ";
        result += temp;
        result += " )";

        return result;
    }
};

std::ostream& operator<<(std::ostream& out, const Token& t)
{
    out << t.ToString();
    return out;
}

template <typename T>
std::ostream& operator<<(std::ostream& out, const std::vector<T>& v)
{
    if (v.empty()) {
        return out;
    }

    for (std::size_t i { 0 }; i < v.size(); ++i) {
        out << v[i] << '\n';
    }


    //out << v.front();

    //for (std::size_t i { 1 }; i < v.size(); ++i) {
    //    out << " " << v[i];
    //}
    return out;
}

// Helps lexer differentiate between numbers (-.5) vs symbols (abc or +)
// Does not handle scientific notation numbers yet.
bool IsNumber(std::string_view str)
{
    if (str.empty()) {
        return false;
    }

    if (str.front() == '-' || str.front() == '+') {
        str.remove_prefix(1);
    }

    bool hasDigit = false;
    bool hasDecimal = false;

    for (char ch : str) {
        if (ch >= '0' && ch <= '9') {
            hasDigit = true;
        }
        else if (ch == '.' && !hasDecimal) {
            hasDecimal = true;
        }
        else {
            return false;
        }
    }

    return hasDigit;
}

// I opted to consume the token during lexing and handle the parentheses by adding 2 tokens.
// This simplifies the lexer state machine but complicates REPL implementation (for the 20m recurse pair-programming interview this is infeasible anyways).
std::vector<Token> Lex(std::istream& input)
{
    using Type = Token::Type;

    std::vector<Token> tokens;
    std::string buffer;

    bool inString = false;

    const auto flushAtom = [&]()
    {
        if (buffer.empty()) {
            return;
        }

        const auto type = IsNumber(buffer)
            ? Type::NUMBER
            : Type::SYMBOL;

        tokens.emplace_back(buffer, type);
        buffer.clear();
    };

    char ch;
    while (input.get(ch))
    {
        // Inside a quoted string, whitespace and
        // parentheses are ordinary characters.
        if (inString)
        {
            if (ch == '"') {
                tokens.emplace_back(buffer, Type::STRING);
                buffer.clear();
                inString = false;
            }
            else {
                buffer += ch;
            }

            continue;
        }

        switch (ch)
        {
            case '(':
                flushAtom();
                tokens.emplace_back("(", Type::LPAREN);
                break;

            case ')':
                flushAtom();
                tokens.emplace_back(")", Type::RPAREN);
                break;

            case '"':
                flushAtom();
                inString = true;
                break;

            default:
                if (std::isspace(static_cast<unsigned char>(ch))) {
                    flushAtom();
                }
                else {
                    buffer += ch;
                }

                break;
        }
    }

    if (input.bad() || !input.eof()) {
        throw std::runtime_error("Input stream failure");
    }

    if (inString) {
        throw std::runtime_error("Unterminated string");
    }

    // Parenthesis balance is checked in parser not here in lexer.

    flushAtom();

    return tokens;
}


struct ASTNode
{
    enum class Type
    {
        UNKNOWN,
        PROGRAM,
        LIST,
        SYMBOL,
        NUMBER,
        STRING,
    };

    Type type_ { Type::UNKNOWN };
    std::string value_ { "" };
    std::vector<ASTNode> children_;

    ASTNode(Type type)
        : type_(type)
    {}

    ASTNode(Type type, std::string_view value)
        : type_(type), value_(value)
    {}
};

ASTNode::Type ConvertToNodeType(const Token::Type tokenType)
{
    using NodeType = ASTNode::Type;
    using TokenType = Token::Type;

    switch (tokenType) {
        case TokenType::NUMBER:
            return NodeType::NUMBER;
        case TokenType::STRING:
            return NodeType::STRING;
        case TokenType::SYMBOL:
            return NodeType::SYMBOL;
        default:
            throw std::runtime_error("Invalid token type for conversion to node type.");
    }
}

void PrintASTNode(std::ostream& out, const ASTNode& node, std::size_t depth)
{
    out << std::string(depth * 2, ' ');

    switch (node.type_) {
        case ASTNode::Type::UNKNOWN: out << "UNKNOWN"; break;
        case ASTNode::Type::PROGRAM: out << "PROGRAM"; break;
        case ASTNode::Type::LIST: out << "LIST"; break;
        case ASTNode::Type::SYMBOL: out << "SYMBOL " << std::quoted(node.value_); break;
        case ASTNode::Type::NUMBER: out << "NUMBER " << std::quoted(node.value_); break;
        case ASTNode::Type::STRING: out << "STRING " << std::quoted(node.value_); break;
    }

    for (const ASTNode& child : node.children_) {
        out << '\n';
        PrintASTNode(out, child, depth + 1);
    }
}

std::ostream& operator<<(std::ostream& out, const ASTNode& node)
{
    PrintASTNode(out, node, 0);
    return out;
}

ASTNode Parse(std::vector<Token>& tokens)
{
    using NodeType = ASTNode::Type;
    using TokenType = Token::Type;
    ASTNode root { NodeType::PROGRAM };
    std::stack<ASTNode*> stack;
    stack.push(&root); // root program node is always on stack

    for (const auto& t : tokens) {
        switch (t.type_) {
            case TokenType::LPAREN: {
                ASTNode& currentLayer { *stack.top() };
                currentLayer.children_.emplace_back(NodeType::LIST);

                // add new level of stack for just-created List node
                stack.push(&currentLayer.children_.back());

                break;
            }
            case TokenType::RPAREN:
                if (stack.size() == 1) {
                    throw std::runtime_error("Found mismatched parentheses.");
                }
                stack.pop();
                break;
            case TokenType::NUMBER:
                [[fallthrough]];
            case TokenType::STRING:
                [[fallthrough]];
            case TokenType::SYMBOL: {
                ASTNode& currentLayer { *stack.top() };

                currentLayer.children_.emplace_back(ConvertToNodeType(t.type_), t.lexeme_);
                break;
            }
            case TokenType::UNKNOWN:
                throw std::runtime_error("Unknown token type encountered.");
        }
    }

    if (stack.size() != 1) {
        throw std::runtime_error("Found mismatched parentheses at the end.");
    }

    return root;
}

using RuntimeValue = std::variant<std::monostate, std::string, std::int64_t, double>;

std::ostream& operator<<(std::ostream& out, const RuntimeValue& value)
{
    std::visit([&](const auto& value) {
        using T = std::decay_t<decltype(value)>;

        if constexpr (std::is_same_v<T, std::monostate>) {
            out << "Unknown runtime value";
        } else {
            out << value;
        }
    }, value);

    return out;
}

RuntimeValue Evaluate(const ASTNode& node)
{
    using NodeType = ASTNode::Type;

    switch (node.type_) {
        case NodeType::NUMBER:
            break;
        case NodeType::LIST:
            break;
        case NodeType::STRING:
            break;
        case NodeType::SYMBOL:
            break;
        case NodeType::PROGRAM:
            // Our parser logic only sets the root node as PROGRAM node type and Interprete() handles that case.
            // Evaluate() is not expected to handle nested PROGRAM nodes.
            throw std::runtime_error("Unexpected PROGRAM node type encountered during AST evaluation.");
        case NodeType::UNKNOWN:
            [[fallthrough]];
        default:
            throw std::runtime_error("Unknown AST node type encounted during evaluation.");
    }
}

// Handles program execution.
void Interprete(const ASTNode& root)
{
    assert(root.type_ == ASTNode::Type::PROGRAM);

    for (const auto& cn : root.children_) {
        std::cout << Evaluate(cn) << '\n';
    }
}

int main(int argc, char* argv[])
{
    std::vector<Token> tokens;

    if (argc == 2) {
        std::ifstream input { argv[1] };
        if (!input.is_open()) {
            return FAILURE;
        }
        tokens = Lex(input);
    }
    else if (argc == 1) {
        tokens = Lex(std::cin);
    }
    else {
        std::cout << "Usage: " << argv[0] << " <path to file> OR " << "echo '(+ 1 2) | " << argv[0] << "\n";
        return FAILURE;
    }

    std::cout << "=== tokens ===\n";
    std::cout << tokens << '\n';

    if (tokens.empty()) {
        std::cout << "No tokens were lexed.\n";
        return SUCCESS;
    }

    const ASTNode program { Parse(tokens) };

    std::cout << "=== AST ===\n";
    std::cout << program << '\n';

    Interprete(program);

    return SUCCESS;
}

