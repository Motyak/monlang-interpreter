#include <monlang-interpreter/builtin/operators.h>

/* impl only */

#include <monlang-interpreter/interpret.h>
#include <monlang-interpreter/InterpretError.h>
#include <monlang-interpreter/builtin/prim_ctors.h>

#include <utils/assert-utils.h>
#include <utils/variant-utils.h>
#include <utils/vec-utils.h>
#include <utils/mem-utils.h>
#include <utils/mystl/myvector.h>

#include <cmath>

#define unless(x) if (!(x))

using Bool = prim_value_t::Bool;
using Byte = prim_value_t::Byte;
using Int = prim_value_t::Int;
using Float = prim_value_t::Float;
using Str = prim_value_t::Str;
using List = prim_value_t::List;
using Map = prim_value_t::Map;

static value_t powByte(Byte firstArgValue, const my::vector<FlattenArg>& args);
static value_t powInt(Int firstArgValue, const my::vector<FlattenArg>& args);
static value_t powFloat(Float firstArgValue, const my::vector<FlattenArg>& args);

extern uint64_t builtin_lambda_id; // defined in src/interpret.cpp

const value_t builtin::op::pow __attribute__((init_priority(3000))) = new_ prim_value_t{prim_value_t::Lambda{
    builtin_lambda_id++,
    IntConst::TWO,
    [](const my::vector<FlattenArg>& args) -> value_t {
        unless (args.size() >= 2) throw InterpretError("**() takes 2+ args");

        auto firstArg = args.at(0);
        auto firstArgValue = evaluateValue(firstArg.expr, firstArg.env);
        firstArgValue = rec_unwrap_typeval(firstArgValue);
        if (std::holds_alternative<struct_value_t*>(firstArgValue)) {
            throw InterpretError("**() first arg cannot be a struct");
        }
        ASSERT (std::holds_alternative<prim_value_t*>(firstArgValue));
        auto firstArgPrimValuePtr = std::get<prim_value_t*>(firstArgValue);
        if (firstArgPrimValuePtr == nullptr) {
            throw InterpretError("**() first arg cannot be $nil");
        }
        auto otherArgs = my::vector<FlattenArg>{args.begin() + 1, args.end()};

        // dispatch impl based on first argument type
        return std::visit(overload{
            [&otherArgs](Byte byte) -> value_t {return powByte(byte, otherArgs);},
            [&otherArgs](Int int_) -> value_t {return powInt(int_, otherArgs);},
            [&otherArgs](Float float_) -> value_t {return powFloat(float_, otherArgs);},

            [](Bool) -> value_t {throw InterpretError("**() first arg cannot be Bool");},
            [](const Str&) -> value_t {throw InterpretError("**() first arg cannot be Str");},
            [](const List&) -> value_t {throw InterpretError("**() first arg cannot be List");},
            [](const Map&) -> value_t {throw InterpretError("**() first arg cannot be Map");},
            [](const prim_value_t::Lambda&) -> value_t {throw InterpretError("**() first arg cannot be Lambda");},

        }, firstArgPrimValuePtr->variant);
    }
}};

static value_t powByte(Byte firstArgValue, const my::vector<FlattenArg>& args) {
    auto res = Int(firstArgValue);

    for (auto arg: args) {
        auto argValue = evaluateValue(arg.expr, arg.env);
        ::activeCallStack.push_back(arg.expr);
        auto intVal = builtin::prim_ctor::Int_(argValue);
        safe_pop_back(::activeCallStack); // arg.expr
        res = std::pow(res, intVal);
    }

    return new_ prim_value_t{Byte(res)};
}

static value_t powInt(Int firstArgValue, const my::vector<FlattenArg>& args) {
    auto res = firstArgValue;

    for (auto arg: args) {
        auto argValue = evaluateValue(arg.expr, arg.env);
        ::activeCallStack.push_back(arg.expr);
        auto intVal = builtin::prim_ctor::Int_(argValue);
        safe_pop_back(::activeCallStack); // arg.expr
        res = std::pow(res, intVal);
    }

    return new_ prim_value_t{res};
}

static value_t powFloat(Float firstArgValue, const my::vector<FlattenArg>& args) {
    auto res = firstArgValue;

    for (auto arg: args) {
        auto argValue = evaluateValue(arg.expr, arg.env);
        ::activeCallStack.push_back(arg.expr);
        auto floatVal = builtin::prim_ctor::Float_(argValue);
        safe_pop_back(::activeCallStack); // arg.expr
        res = std::pow(res, floatVal);
    }

    return new_ prim_value_t{res};
}
