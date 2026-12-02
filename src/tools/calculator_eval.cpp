// src/tools/calculator_eval.cpp — YOU IMPLEMENT (spec §4.6).
//
// calc_evaluate: evaluate a well-formed token list with two stacks
// (one for numbers, one for operators and '('). See spec §4.6 and the
// worked trace in Appendix C. std::stack or std::vector are both fine.

#include "tools/calculator.h"


#include <stack>
#include <string>


namespace {

// returns the precedence of an operator
int precedence(CalcToken::Kind kind)
{
    if (kind == CalcToken::Kind::Times || kind == CalcToken::Kind::Divide){
        return 2;
    }

    if (kind == CalcToken::Kind::Plus || kind == CalcToken::Kind::Minus){
        return 1;
    }

    return 0;
}


// true only for the four binary operators
bool is_operator(CalcToken::Kind kind)
{
    return kind == CalcToken::Kind::Plus || kind == CalcToken::Kind::Minus ||
            kind == CalcToken::Kind::Times || kind == CalcToken::Kind::Divide;
}


// applies the operator on top of ops to the top two values
bool apply_top(std::stack<double>& values, std::stack<CalcToken::Kind>& ops, std::string* error)
{
    if (ops.empty()){
        *error = "missing operator";
        return false;
    }

    CalcToken::Kind op = ops.top();
    ops.pop();

    if (!is_operator(op)){
        *error = "invalid operator";
        return false;
    }

    // need both a left and right operand
    if (values.size() < 2){
        *error = "missing operand";
        return false;
    }

    double right = values.top();
    values.pop();

    double left = values.top();
    values.pop();

    double result = 0.0;

    switch (op){
        case CalcToken::Kind::Plus:
            result = left + right;
            break;

        case CalcToken::Kind::Minus:
            result = left - right;
            break;

        case CalcToken::Kind::Times:
            result = left * right;
            break;

        case CalcToken::Kind::Divide:
            if (right == 0.0){
                *error = "division by zero";
                return false;
            }

            result = left / right;
            break;

        default:
            *error = "invalid operator";
            return false;
    }

    values.push(result);
    return true;
}


} // namespace



bool calc_evaluate(const std::vector<CalcToken>& tokens, double* out, std::string* error)
{
    std::stack<double> values;
    std::stack<CalcToken::Kind> ops;


    for (const CalcToken& token : tokens){

        if (token.kind == CalcToken::Kind::Number){
            values.push(token.value);
        }

        else if (token.kind == CalcToken::Kind::LParen){
            ops.push(token.kind);
        }

        else if (token.kind == CalcToken::Kind::RParen){

            // apply everything inside the parentheses
            while (!ops.empty() && ops.top() != CalcToken::Kind::LParen){
                if (!apply_top(values, ops, error)){
                    return false;
                }
            }

            if (ops.empty()){
                *error = "missing '('";
                return false;
            }

            // remove the matching '('
            ops.pop();
        }

        else if (is_operator(token.kind)){

            // >= makes operators of equal precedence evaluate left to right
            while (!ops.empty() &&
                   ops.top() != CalcToken::Kind::LParen &&
                   precedence(ops.top()) >= precedence(token.kind)){

                if (!apply_top(values, ops, error)){
                    return false;
                }
            }

            ops.push(token.kind);
        }

        else{
            *error = "invalid token";
            return false;
        }
    }


    // apply any operators still waiting
    while (!ops.empty()){

        if (ops.top() == CalcToken::Kind::LParen){
            *error = "missing ')'";
            return false;
        }

        if (!apply_top(values, ops, error)){
            return false;
        }
    }


    if (values.size() != 1){
        *error = "invalid expression";
        return false;
    }




    *out = values.top();
    error->clear();

    return true;
}