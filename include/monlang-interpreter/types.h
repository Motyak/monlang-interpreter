/*
    standalone header, no .cpp

    defines types:
    value_t
    nil_value_t
    prim_value_t
    type_value_t
    struct_value_t
    enum_value_t
    thunk_t
    thunk_with_memoization_t
*/

#ifndef TYPES_H
#define TYPES_H

#include <monlang-interpreter/MapKeyCmp.h>
#include <monlang-LV2/ast/expr/FunctionCall.h>

#include <utils/mystl/mystring.h>
#include <utils/mystl/myvector.h>
#include <utils/mystl/mymap.h>
#include <utils/mystl/myfunction.h>

#include <variant>
#include <cstdint>
#include <map>
#include <functional>
#include <optional>
#include <any>

#define nil_value_t() ((prim_value_t*)nullptr)

struct Environment;

// flatten / normalized argument
struct FlattenArg : public FunctionCall::Argument {
    Environment* env = nullptr;
    std::optional<std::any> varargsPassByDelay = std::nullopt;
    //            ^~~~~~~~ Environment::PassByDelay_Variant**
};

struct prim_value_t;
struct type_value_t;
struct struct_value_t;
struct enum_value_t;
struct FieldLvalue;

using value_t = std::variant<
    prim_value_t*, // primitive
    /* user-defined */
    type_value_t*,
    struct_value_t*,
    enum_value_t*,

    char*, // for evaluating Str subscript as lvalue
    FieldLvalue* // for evaluating FieldAccess as lvalue
>;

struct prim_value_t {
    using Bool = bool;
    using Byte = uint8_t;
    using Int = int64_t;
    using Float = double;
    using Str = my::string;
    using List = my::vector<value_t>;
    using Map = my::map<value_t, value_t, MapKeyCmp>;

    struct Lambda {
        uint64_t id;
        value_t requiredArgs;
        my::function<value_t(const my::vector<FlattenArg>&)> stdfunc;
    };

    using Variant = std::variant<
        Bool,
        Byte,
        Int,
        Float,
        Str,
        List,
        Map,
        Lambda
    >;
    Variant variant;
};

inline prim_value_t::Bool asBool(const prim_value_t& val) {return std::get<prim_value_t::Bool>(val.variant);}
inline prim_value_t::Byte asByte(const prim_value_t& val) {return std::get<prim_value_t::Byte>(val.variant);}
inline prim_value_t::Int asInt(const prim_value_t& val) {return std::get<prim_value_t::Int>(val.variant);}
inline prim_value_t::Float asFloat(const prim_value_t& val) {return std::get<prim_value_t::Float>(val.variant);}
inline prim_value_t::Str asStr(const prim_value_t& val) {return std::get<prim_value_t::Str>(val.variant);}
inline prim_value_t::List asList(const prim_value_t& val) {return std::get<prim_value_t::List>(val.variant);}
inline prim_value_t::Map asMap(const prim_value_t& val) {return std::get<prim_value_t::Map>(val.variant);}
inline prim_value_t::Lambda asLambda(const prim_value_t& val) {return std::get<prim_value_t::Lambda>(val.variant);}

struct type_value_t {
    my::string typeTag;
    value_t underlyingVal;
};

struct struct_value_t {
    my::string type;

    struct Field {
        my::string type;
        my::string name;
        value_t val;
    };
    my::vector<Field> fields;
};

struct enum_value_t {
    my::string type;
    uint64_t ordinal; // used in MapKeyCmp and gt
    my::string enumerator; // used in print()
    value_t enumerate;
};

struct FieldLvalue {
    my::string type;
    value_t* lvalue;
};

template <typename R>
class thunk_t {
  protected:
    my::function<R()> fn;

  public:
    thunk_t(my::function<R()> fn) : fn(std::move(fn)){}
    virtual R operator()();
};

template <typename R>
class thunk_with_memoization_t : public thunk_t<R> {
  public:
    std::optional<R> memoized;

    thunk_with_memoization_t(my::function<R()> fn) : thunk_t<R>(std::move(fn)){}
    R operator()() override;
};

template <typename R>
R thunk_t<R>::operator()() {
    return this->fn();
}

template <typename R>
R thunk_with_memoization_t<R>::operator()() {
    if (!this->memoized) {
        this->memoized = this->fn();
    }
    return *this->memoized;
}

inline bool is_nil(const value_t& value) {
    return std::visit(
        [](auto* value){return value == nullptr;}
        , value
    );
}

inline value_t rec_unwrap_typeval(value_t value) {
    LOOP:
    if (std::holds_alternative<type_value_t*>(value)) {
        value = std::get<type_value_t*>(value)->underlyingVal;
        goto LOOP;
    }
    if (std::holds_alternative<enum_value_t*>(value)) {
        value = std::get<enum_value_t*>(value)->enumerate;
        goto LOOP;
    }
    return value;
}

inline value_t* rec_unwrap_typeval(value_t* value) {
    LOOP:
    if (std::holds_alternative<type_value_t*>(*value)) {
        value = &std::get<type_value_t*>(*value)->underlyingVal;
        goto LOOP;
    }
    if (std::holds_alternative<enum_value_t*>(*value)) {
        value = &std::get<enum_value_t*>(*value)->enumerate;
        goto LOOP;
    }
    return value;
}

// this ver. of is_nil works with enum as well
inline bool is_enum_nil(value_t value) {
    value = rec_unwrap_typeval(value);
    return std::visit(
        [](auto* value){return value == nullptr;}
        , value
    );
}

#endif // TYPES_H
