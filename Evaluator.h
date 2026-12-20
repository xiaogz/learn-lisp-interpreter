#pragma once

#include "Common.h"

#include <cassert>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>

using RuntimeValue = std::variant<std::monostate, std::string, std::int64_t, double>;

inline RuntimeValue Evaluate(const ASTNode& node); // fwd-decl so EvaluateList can recurse into it

inline std::ostream& operator<<(std::ostream& out, const RuntimeValue& value)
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

inline RuntimeValue EvaluateNumber(const ASTNode& node)
{
    assert(node.type_ == ASTNode::Type::NUMBER && "Expected NUMBER node type in EvaluateNumber");

    std::size_t consumed { 0 };
    if (node.value_.find('.') != std::string::npos) {
        const double value { std::stod(node.value_, &consumed) };
        if (consumed != node.value_.size()) {
            throw std::invalid_argument("Invalid number: " + node.value_);
        }
        return value;
    }

    const std::int64_t value { std::stoll(node.value_, &consumed) };
    if (consumed != node.value_.size()) {
        throw std::invalid_argument("Invalid number: " + node.value_);
    }
    return value;
}

inline RuntimeValue EvaluateList(const ASTNode& node)
{
    assert(node.type_ == ASTNode::Type::LIST && "Expected LIST node type in EvaluateList");

    if (node.children_.empty()) {
        throw std::runtime_error("Cannot evaluate an empty list");
    }

    const ASTNode& op = node.children_.front();
    if (op.type_ != ASTNode::Type::SYMBOL) {
        throw std::runtime_error("Expected an operator symbol");
    }

    if (op.value_ == "+") {
        if (node.children_.size() != 3) {
            throw std::runtime_error("+ expects two arguments");
        }

        const RuntimeValue left = Evaluate(node.children_[1]);
        const RuntimeValue right = Evaluate(node.children_[2]);

        const auto* leftInt = std::get_if<std::int64_t>(&left);
        const auto* rightInt = std::get_if<std::int64_t>(&right);

        if (leftInt && rightInt) {
            // Check before adding: signed integer overflow is undefined behavior.
            if ((*rightInt > 0 && *leftInt > std::numeric_limits<std::int64_t>::max() - *rightInt) ||
                (*rightInt < 0 && *leftInt < std::numeric_limits<std::int64_t>::min() - *rightInt)) {
                throw std::overflow_error("integer addition overflow");
            }

            return *leftInt + *rightInt;
        }

        // At least one operand must be a double for a valid mixed-type addition.
        // Only allows double and std::int64_t types.
        const auto ToDouble = [](const RuntimeValue& value) -> double {
            if (const auto* number = std::get_if<double>(&value)) {
                return *number;
            }
            if (const auto* number = std::get_if<std::int64_t>(&value)) {
                return static_cast<double>(*number);
            }
            throw std::runtime_error("+ expects numeric arguments");
        };

        return ToDouble(left) + ToDouble(right);
    }

    throw std::runtime_error("Unknown operator: " + op.value_);
}

// TODO:
inline RuntimeValue Evaluate(const ASTNode& node)
{
    using NodeType = ASTNode::Type;

    switch (node.type_) {
        case NodeType::NUMBER:
            return EvaluateNumber(node);
        case NodeType::LIST:
            return EvaluateList(node);
        case NodeType::STRING:
            return node.value_;
        case NodeType::SYMBOL:
            // TODO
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

    return std::monostate{}; // temp mitigation to avoid trace trap
}

