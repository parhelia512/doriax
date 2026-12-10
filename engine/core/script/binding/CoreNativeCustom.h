// (c) Eduardo Doria and contributors
// SPDX-License-Identifier: MIT

#pragma once

#include "NativeBindings.h"
#include "ScriptRuntime.h"
#include "Log.h"
#include "Scene.h"
#include "networking/Network.h"

#include <stdexcept>

namespace doriax::NativeBinding {
namespace CoreNativeDetail {

// Keep these tags and numeric representations in step with CoreClassesLua.cpp.
template<class T>
inline bool readValue(Packet& packet, Value& output) {
    T value{};
    if (!packet.readValue(value)) return false;
    output = wrap(std::move(value));
    return true;
}

inline bool readPacketValue(Packet& packet, Value& output) {
    switch (packet.peekValue()) {
        case PacketValue::NIL:
            output = {};
            return packet.readNil();
        case PacketValue::BOOL_FALSE:
        case PacketValue::BOOL_TRUE: return readValue<bool>(packet, output);
        case PacketValue::INT: return readValue<long long>(packet, output);
        case PacketValue::FLOAT:
        case PacketValue::DOUBLE: return readValue<double>(packet, output);
        case PacketValue::STRING: return readValue<std::string>(packet, output);
        case PacketValue::VECTOR2: return readValue<Vector2>(packet, output);
        case PacketValue::VECTOR3: return readValue<Vector3>(packet, output);
        case PacketValue::VECTOR4: return readValue<Vector4>(packet, output);
        case PacketValue::QUATERNION: return readValue<Quaternion>(packet, output);
        default: return false;
    }
}

inline bool writePacketValue(Packet& packet, const Value& value) {
    return std::visit([&](const auto& item) {
        using T = std::decay_t<decltype(item)>;
        if constexpr (std::is_same_v<T, std::monostate>) {
            packet.writeNil();
        } else if constexpr (std::is_same_v<T, int64_t>) {
            packet.writeValue(static_cast<long long>(item));
        } else if constexpr (std::is_same_v<T, bool> || std::is_same_v<T, double> ||
                             std::is_same_v<T, std::string>) {
            packet.writeValue(item);
        } else if constexpr (std::is_same_v<T, Object>) {
            if (auto* v = unwrap<const Vector2>(value)) packet.writeValue(*v);
            else if (auto* v = unwrap<const Vector3>(value)) packet.writeValue(*v);
            else if (auto* v = unwrap<const Vector4>(value)) packet.writeValue(*v);
            else if (auto* v = unwrap<const Quaternion>(value)) packet.writeValue(*v);
            else return false;
        } else {
            return false;
        }
        return true;
    }, value.data);
}

inline const std::string& text(const Value& value) {
    return std::get<std::string>(value.data);
}

inline bool isText(const Value& value) {
    return std::holds_alternative<std::string>(value.data);
}

inline Value registerRpc(const Value&, const Arguments& args) {
    if (!args.adapter || !args.adapter->retainRpc) {
        throw std::runtime_error("Network.registerRpc: no script callback adapter");
    }
    auto retained = args.adapter->retainRpc(args[1], args.size() == 3 ? &text(args[2]) : nullptr);
    if (!retained.callback || retained.tag.empty()) {
        throw std::runtime_error("Network.registerRpc: expected a callable or a script and method name");
    }
    Network::registerRawRpc(text(args[0]), [callback = std::move(retained.callback)](int sender, Packet& packet) {
        constexpr size_t maxRpcValues = 64;
        Value::Array values{wrap(sender)};
        while (packet.getRemaining() > 0) {
            Value value;
            if (values.size() > maxRpcValues || !readPacketValue(packet, value)) {
                Log::error("Network: wrong values in an RPC from peer %i", sender);
                return;
            }
            values.push_back(std::move(value));
        }
        callback(values);
    }, retained.tag);
    return {};
}

inline Value sendRpc(const Arguments& args, NetworkDelivery delivery) {
    Packet values;
    for (size_t i = 2; i < args.size(); ++i) {
        if (!writePacketValue(values, args[i])) {
            throw std::runtime_error("Network: an RPC sends nil, booleans, numbers, strings, vectors and quaternions");
        }
    }
    return wrap(Network::sendRpc(static_cast<int>(std::get<int64_t>(args[0].data)), text(args[1]), values, delivery));
}

inline Value registerSync(const Value&, const Arguments& args) {
    if (!args.adapter || !args.adapter->retainSync) {
        throw std::runtime_error("Network.sync: no script callback adapter");
    }
    const auto& name = text(args[1]);
    const auto* method = args.size() == 3 ? std::get_if<std::string>(&args[2].data) : nullptr;
    auto sync = args.adapter->retainSync(args[0], name, method);
    if (!sync.scene || !sync.access.callback || sync.access.tag.empty()) {
        throw std::runtime_error("Network.sync: the first argument is the script, self");
    }
    struct Access { Callback callback; bool warned = false; };
    auto access = std::make_shared<Access>(Access{std::move(sync.access.callback)});
    Network::syncRaw(sync.scene, sync.entity, name,
        [access, name](Packet& packet) {
            if (!writePacketValue(packet, access->callback({}))) {
                packet.writeNil();
                if (!access->warned) {
                    Log::error("Network.sync: field '%s' can't be sent, the clients get nil", name.c_str());
                    access->warned = true;
                }
            }
        },
        [access](Packet& packet) {
            Value value;
            if (readPacketValue(packet, value)) access->callback({std::move(value)});
        }, sync.access.tag);
    return {};
}

inline Value findScript(const Value& self, const Arguments& args) {
    auto* registry = unwrap<EntityRegistry>(self);
    if (!registry || !args.adapter) return {};
    const auto entity = static_cast<Entity>(std::get<int64_t>(args[0].data));
    if (auto* scripts = registry->findComponent<ScriptComponent>(entity)) {
        for (const auto& entry : scripts->scripts) {
            const auto& handle = entry.runtimeHandle;
            if (entry.className == text(args[1]) && entry.type == args.adapter->scriptType &&
                handle.type == entry.type && ScriptRuntime::getInstance(handle)) {
                return wrap(ScriptInstance{handle});
            }
        }
    }
    return {};
}

} // namespace CoreNativeDetail

inline void bindCoreNativeCustom(Registry& registry) {
    using namespace CoreNativeDetail;
    auto& network = registry.find(typeid(Network))->statics.functions;
    network["registerRpc"].overloads.push_back({[](const Value&, const Arguments& args) {
        return (args.size() == 2 || (args.size() == 3 && isText(args[2]))) && isText(args[0]) ? 0 : -1;
    }, registerRpc});
    auto sendScore = [](const Value&, const Arguments& args) {
        return args.size() >= 2 && std::holds_alternative<int64_t>(args[0].data) && isText(args[1]) ? 0 : -1;
    };
    network["rpc"].overloads.push_back({sendScore, [](const Value&, const Arguments& args) {
        return sendRpc(args, NetworkDelivery::RELIABLE);
    }});
    network["rpcUnreliable"].overloads.push_back({sendScore, [](const Value&, const Arguments& args) {
        return sendRpc(args, NetworkDelivery::UNRELIABLE);
    }});
    network["sync"].overloads.push_back({[](const Value&, const Arguments& args) {
        return (args.size() == 2 || (args.size() == 3 && (isText(args[2]) ||
            std::holds_alternative<std::monostate>(args[2].data)))) && isText(args[1]) ? 0 : -1;
    }, registerSync});
    registry.find(typeid(EntityRegistry))->instance.functions["findScript"].overloads.push_back({
        [](const Value& self, const Arguments& args) {
            return args.size() == 2 && std::holds_alternative<int64_t>(args[0].data) && isText(args[1]) &&
                unwrap<EntityRegistry>(self) ? 0 : -1;
        }, findScript});
}

} // namespace doriax::NativeBinding
