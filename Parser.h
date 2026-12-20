#pragma once

#include "Common.h"

#include <stack>
#include <vector>

inline ASTNode Parse(std::vector<Token>& tokens)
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

