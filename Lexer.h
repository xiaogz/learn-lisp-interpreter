#pragma once

#include "Common.h"

#include <fstream>
#include <string_view>
#include <vector>

// Helps lexer differentiate between numbers (-.5) vs symbols (abc or +)
// Does not handle scientific notation numbers yet.
inline bool IsNumber(std::string_view str)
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
inline std::vector<Token> Lex(std::istream& input)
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

