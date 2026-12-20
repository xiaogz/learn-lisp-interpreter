#include "Common.h"
#include "Lexer.h"
#include "Parser.h"
#include "Evaluator.h"

#include <cassert>
#include <fstream>
#include <iostream>
#include <vector>

// Handles program execution.
void Interprete(const ASTNode& root)
{
    assert(root.type_ == ASTNode::Type::PROGRAM);

    std::cout << "=== Eval results ===\n";
    for (const auto& cn : root.children_) {
        std::cout << Evaluate(cn) << '\n';
    }
    std::cout << '\n';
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
    std::cout << '\n';

    Interprete(program);

    return SUCCESS;
}

