#include "Common.h"
#include "Lexer.h"
#include "Parser.h"

#include <cassert>
#include <fstream>
#include <iostream>
#include <ostream>
#include <stdexcept>
#include <variant>
#include <vector>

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

