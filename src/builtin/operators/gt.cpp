#include <monlang-interpreter/builtin/operators.h>

/* impl only */

#include <monlang-interpreter/builtin/prim_ctors.h>
#include <monlang-interpreter/interpret.h>
#include <monlang-interpreter/InterpretError.h>

#include <utils/assert-utils.h>
#include <utils/variant-utils.h>
#include <utils/vec-utils.h>
#include <utils/mem-utils.h>
#include <utils/mystl/myvector.h>

#define unless(x) if (!(x))

using Int = prim_value_t::Int;
using Byte = prim_value_t::Byte;
using Bool = prim_value_t::Bool;
using Float = prim_value_t::Float;
using Str = prim_value_t::Str;
using List = prim_value_t::List;
using Map = prim_value_t::Map;

static int compareValue(const value_t&, const value_t&);
static int comparePrimValPtr(prim_value_t*, const value_t&);

extern uint64_t builtin_lambda_id; // defined in src/interpret.cpp

const value_t builtin::op::gt __attribute__((init_priority(3000))) = new_ prim_value_t{prim_value_t::Lambda{
    builtin_lambda_id++,
    IntConst::TWO,
    [](const my::vector<FlattenArg>& args) -> value_t {
        unless (args.size() >= 2) throw InterpretError(">() takes 2+ argument");
        value_t lhsVal;
        bool res = true;
        bool first_it = true;
        for (auto arg: args) {
            auto argVal = evaluateValue(arg.expr, arg.env);
            ::activeCallStack.push_back(arg.expr);
            if (is_nil(argVal)) {
                throw InterpretError(">() arg cannot be $nil");
            }
            safe_pop_back(::activeCallStack);

            /* compare with lhs (arg from last iteration) */
            if (!first_it) {
                ::activeCallStack.push_back(arg.expr);
                res &= compareValue(lhsVal, argVal) > 0;
            }

            if (res == false) {
                return BoolConst::FALSE;
            }

            // setup for next iteration
            lhsVal = argVal;
            first_it = false;
        }
        return BoolConst::TRUE;
    }
}};

static int compareValue(const value_t& lhsVal, const value_t& rhsVal) {
    return std::visit(overload{
        [rhsVal](prim_value_t* lhsPrimValPtr) -> int {
            return comparePrimValPtr(lhsPrimValPtr, rhsVal);
        },
        [rhsVal](type_value_t* lhs) -> int {
            auto unwrapped_lhs = rec_unwrap_typeval(lhs->underlyingVal);
            return compareValue(unwrapped_lhs, rhsVal);
        },
        [](struct_value_t*) -> int {
            throw InterpretError(">() lhs cannot be a struct");
        },
        [rhsVal](enum_value_t* lhs) -> int {
            unless (std::holds_alternative<enum_value_t*>(rhsVal)) {
                throw InterpretError(">() rhs isn't an enum");
            }
            auto* rhs_enum = std::get<enum_value_t*>(rhsVal);
            unless (lhs->type == rhs_enum->type) {
                throw InterpretError(">() rhs is a different enum");
            }
            return lhs->ordinal > rhs_enum->ordinal;
        },
        [](char*) -> int {
            SHOULD_NOT_HAPPEN();
        },
        [](FieldLvalue*) -> int {
            SHOULD_NOT_HAPPEN();
        },
    }, lhsVal);
}

static int comparePrimValPtr(prim_value_t* primValPtr_lhs, const value_t& rhs) {
    ASSERT (primValPtr_lhs != nullptr);
    return std::visit(overload{
        [rhs](Bool bool_) -> int {
            auto rhsAsBool = builtin::prim_ctor::Bool_(rhs);
            safe_pop_back(::activeCallStack); // from before compareValue() call
            return bool_ < rhsAsBool? -1 : bool_ > rhsAsBool? 1 : 0;
        },
        [rhs](Byte byte) -> int {
            auto rhsAsByte = builtin::prim_ctor::Byte_(rhs);
            safe_pop_back(::activeCallStack); // from before compareValue() call
            return byte < rhsAsByte? -1 : byte > rhsAsByte? 1 : 0;
        },
        [rhs](Int int_) -> int {
            auto rhsAsInt = builtin::prim_ctor::Int_(rhs);
            safe_pop_back(::activeCallStack); // from before compareValue() call
            return int_ < rhsAsInt? -1 : int_ > rhsAsInt? 1 : 0;
        },
        [rhs](Float float_) -> int {
            auto rhsAsFloat = builtin::prim_ctor::Float_(rhs);
            safe_pop_back(::activeCallStack); // from before compareValue() call
            return float_ < rhsAsFloat? -1 : float_ > rhsAsFloat? 1 : 0;
        },
        [rhs](const Str& str) -> int {
            auto rhsAsStr = builtin::prim_ctor::Str_(rhs);
            return str < rhsAsStr? -1 : str > rhsAsStr? 1 : 0;
        },
        [](const List&) -> int {
            throw InterpretError(">() lhs cannot be a List");
        },
        [](const Map&) -> int {
            throw InterpretError(">() lhs cannot be a Map");
        },
        [](const prim_value_t::Lambda&) -> int {
            throw InterpretError(">() lhs cannot be a Lambda");
        },
    }, primValPtr_lhs->variant);
}
