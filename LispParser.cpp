#include <fstream>
#include <iostream>
#include <ostream>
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

// I opted to consume the token during lexing and handle the closing parentheses by adding 2 tokens.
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

    static constexpr char ch_doublequote { '"' };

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

// TODO: change return type and implementing building AST
void Parse(const std::vector<Token>& tokens)
{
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

    std::cout << tokens << '\n';

    //// TODO
    //Parse(tokens);


    return SUCCESS;
}

