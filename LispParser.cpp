#include <fstream>
#include <iostream>
#include <ostream>

constexpr int SUCCESS { 0 };
constexpr int FAILURE { 1 };

struct Token
{
    enum class Type
    {
        LPAREN,
        RPAREN,
        NUMBER,
        STRING,
        SYMBOL,
    };

    std::string lexeme_;
    Type type_;
};

std::ostream& operator<<(std::ostream& out, const Token& t)
{
    out << t.lexeme_;
    return out;
}

template <typename T>
std::ostream& operator<<(std::ostream& out, const std::vector<T>& v)
{
    if (v.empty()) {
        return out;
    }

    std::size_t i { 0 };
    out << v[i];
    for (; i < v.size(); ++i) {
        out << " " << v[i];
    }
    return out;
}

void Tokenize(std::istream& input)
{
    while (input >> std::ws)
    {
        auto ch = input.peek();

        if (ch == std::istream::traits_type::eof())
            break;

        if (ch == '(' || ch == ')')
        {
            input.get();
            // Emit parenthesis token
        }
        else
        {
            // Consume an identifier, number, etc.
        }
    }
}

std::vector<Token> Lex(std::istream& input)
{
    std::vector<Token> tokens;

    char ch;
    while (input.get(ch)) {
    }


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

