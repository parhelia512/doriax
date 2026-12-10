// (c) Eduardo Doria and contributors
// SPDX-License-Identifier: MIT

#include "ScriptProxy.h"

#ifdef DORIAX_RUBY
#include "binding/RubyNative.h"
#include <mruby/data.h>
#include <mruby/error.h>
#include <new>

namespace doriax::ScriptProxy {
namespace {

constexpr char className[] = "DoriaxScriptReference";
const mrb_data_type referenceType = {className, mrb_free};

struct ReadArgument {
    mrb_value input;
    NativeBinding::Value& output;
};

mrb_value readArgument(mrb_state* mrb, void* context) {
    auto& argument = *static_cast<ReadArgument*>(context);
    argument.output = RubyNative::read(mrb, argument.input);
    return mrb_nil_value();
}

mrb_value pushResult(mrb_state* mrb, void* context) {
    return RubyNative::push(mrb, *static_cast<NativeBinding::Value*>(context));
}

mrb_value dispatch(mrb_state* mrb, mrb_value self) {
    const auto* handle = DATA_GET_PTR(mrb, self, &referenceType, ScriptRuntimeHandle);
    if (!handle || !isAlive(*handle)) mrb_raise(mrb, E_RUNTIME_ERROR, "stale script reference");
    mrb_sym key;
    const mrb_value* argv;
    mrb_value block;
    mrb_int argc;
    mrb_get_args(mrb, "n*&", &key, &argv, &argc, &block);
    if (!mrb_nil_p(block)) mrb_raise(mrb, E_ARGUMENT_ERROR, "script references do not accept blocks");
    mrb_int size;
    const auto* text = mrb_sym_name_len(mrb, key, &size);
    const char* error = nullptr;
    mrb_bool raised = false;
    mrb_value result;
    {
        std::string name(text, size);
        Operation op = Operation::Call;
        if (!name.empty() && name.back() == '=') {
            name.pop_back();
            op = Operation::Set;
            if (argc != 1) error = "script property assignment expects one value";
        } else {
            switch (member(*handle, name)) {
                case Member::Stale: error = "stale script reference"; break;
                case Member::Missing: error = "unknown cross-language script member"; break;
                case Member::Method: break;
                case Member::Property:
                    op = Operation::Get;
                    if (argc != 0) error = "script property does not accept arguments";
                    break;
            }
        }
        if (!error) {
            Values args(static_cast<size_t>(argc));
            for (mrb_int i = 0; i < argc; ++i) {
                ReadArgument argument{argv[i], args[i]};
                result = mrb_protect_error(mrb, readArgument, &argument, &raised);
                if (raised) break;
            }
            NativeBinding::Value out;
            if (!raised) {
                if (access(*handle, op, name, args, out)) {
                    if (op == Operation::Set) return argv[0];
                    result = mrb_protect_error(mrb, pushResult, &out, &raised);
                    if (!raised) return result;
                } else {
                    error = "cross-language script access failed";
                }
            }
        }
    }
    if (raised) mrb_exc_raise(mrb, result);
    mrb_raise(mrb, E_RUNTIME_ERROR, error);
    return mrb_nil_value();
}

} // namespace

mrb_value pushRuby(mrb_state* mrb, ScriptRuntimeHandle handle) {
    auto* cls = mrb_class_defined(mrb, className) ? mrb_class_get(mrb, className) : nullptr;
    if (!cls) {
        cls = mrb_define_class(mrb, className, mrb->object_class);
        mrb_undef_class_method(mrb, cls, "new");
        mrb_define_private_method(mrb, cls, "method_missing", dispatch, MRB_ARGS_ANY());
    }
    auto* data = mrb_data_object_alloc(mrb, cls, nullptr, &referenceType);
    data->data = new (mrb_malloc(mrb, sizeof(handle))) ScriptRuntimeHandle(handle);
    return mrb_obj_value(data);
}

} // namespace doriax::ScriptProxy
#endif
