#pragma once

#include <iomanip>
#include <iostream>
#include <string>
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

inline std::ostream& operator<<(std::ostream& out, const Token& t)
{
    out << t.ToString();
    return out;
}

template <typename T>
inline std::ostream& operator<<(std::ostream& out, const std::vector<T>& v)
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

inline ASTNode::Type ConvertToNodeType(const Token::Type tokenType)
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

inline void PrintASTNode(std::ostream& out, const ASTNode& node, std::size_t depth)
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

inline std::ostream& operator<<(std::ostream& out, const ASTNode& node)
{
    PrintASTNode(out, node, 0);
    return out;
}

