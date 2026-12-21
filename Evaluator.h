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
        size_t i { 1 };

        double sum { 0 };
        for (; i < node.children_.size(); ++i) {
            const RuntimeValue temp { Evaluate(node.children_[i]) };
            const auto* temp_int { std::get_if<std::int64_t>(&temp) };
            const auto* temp_double { std::get_if<double>(&temp) };
            if (!temp_int && !temp_double) {
                throw std::runtime_error("Expected a number (int or double) in addition operation");
            }
            else if (temp_int) {
                sum += static_cast<double>(*temp_int);
            }
            else {
                // it is a double
                sum += *temp_double;
            }
        }

        return sum;
    }
    else if (op.value_ == "*")
    {
        size_t i { 1 };

        double product { 1 };
        for (; i < node.children_.size(); ++i) {
            const RuntimeValue temp { Evaluate(node.children_[i]) };
            const auto* temp_int { std::get_if<std::int64_t>(&temp) };
            const auto* temp_double { std::get_if<double>(&temp) };
            if (!temp_int && !temp_double) {
                throw std::runtime_error("Expected a number (int or double) in multiplication operation");
            }
            else if (temp_int) {
                product *= static_cast<double>(*temp_int);
            }
            else {
                // it is a double
                product *= *temp_double;
            }
        }

        return product;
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

