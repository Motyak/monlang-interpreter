#include <monlang-interpreter/builtin/prim_ctors.h>

/* impl only */
#include <monlang-interpreter/interpret.h>
#include <monlang-interpreter/InterpretError.h>

#include <utils/assert-utils.h>
#include <utils/variant-utils.h>
#include <utils/mem-utils.h>
#include <utils/mystl/myvector.h>

extern uint64_t builtin_lambda_id; // defined in src/interpret.cpp

const value_t builtin::prim_ctor::List __attribute__((init_priority(3000))) = new_ prim_value_t{prim_value_t::Lambda{
    builtin_lambda_id++,
    IntConst::ZERO,
    [](const my::vector<FlattenArg>& args) -> value_t {
        prim_value_t::List res;
        res.reserve(args.size());
        for (auto arg: args) {
            auto currArgVal = evaluateValue(arg.expr, arg.env);
            res.push_back(currArgVal);
        }
        return new_ prim_value_t{res};
    }
}};

// FROM NOW ON, WE DEFINE FOR `List_` /////////////////

static prim_value_t::List to_list(const prim_value_t&);
static prim_value_t::List to_list(const type_value_t&);
static prim_value_t::List to_list(const struct_value_t&);
static prim_value_t::List to_list(const enum_value_t&);

prim_value_t::List builtin::prim_ctor::List_(value_t container) {
    container = rec_unwrap_typeval(container);
    return std::visit(overload{
        [](auto* val) -> prim_value_t::List {
            if (val == nullptr){
                throw InterpretError("$nil is not a container");
            }
            else {
                return to_list(*val);
            }
        },
        [](char*) -> prim_value_t::List {SHOULD_NOT_HAPPEN();},
        [](FieldLvalue*) -> prim_value_t::List {SHOULD_NOT_HAPPEN();},
    }, container);
}

static prim_value_t::List to_list(const prim_value_t& primVal) {
    return std::visit(overload{
        [](const prim_value_t::Str& str) -> prim_value_t::List {
            prim_value_t::List res;
            res.reserve(str.size());
            for (auto c: str) {
                res.push_back(new_ prim_value_t{prim_value_t::Byte(c)});
            }
            return res;
        },
        [](const prim_value_t::List& list) -> prim_value_t::List {return list;},
        [](const prim_value_t::Map& map) -> prim_value_t::List {
            auto res = prim_value_t::List();
            res.reserve(map.size());
            for (const auto& [key, val]: map) {
                res.push_back(new_ prim_value_t(prim_value_t::List{key, val})); // no need for any deepcopy
                                                                               // apparently...
            }
            return res;
        },

        [](prim_value_t::Bool) -> prim_value_t::List {throw InterpretError("Bool is not a container");},
        [](prim_value_t::Byte) -> prim_value_t::List {throw InterpretError("Byte is not a container");},
        [](prim_value_t::Int) -> prim_value_t::List {throw InterpretError("Int is not a container");},
        [](prim_value_t::Float) -> prim_value_t::List {throw InterpretError("Float is not a container");},
        [](const prim_value_t::Lambda&) -> prim_value_t::List {throw InterpretError("Lambda is not a container");},
    }, primVal.variant);
}

static prim_value_t::List to_list(const type_value_t&) {
    SHOULD_NOT_HAPPEN(); // rec_unwrap_typeval() called in List_
}

static prim_value_t::List to_list(const struct_value_t&) {
    throw InterpretError("a struct val is not a container");
}

static prim_value_t::List to_list(const enum_value_t&) {
    SHOULD_NOT_HAPPEN(); // rec_unwrap_typeval() called in Bool_
}
