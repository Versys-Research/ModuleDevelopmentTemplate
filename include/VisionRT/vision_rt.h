#ifndef VISION_RT_H
#define VISION_RT_H

#include "VisionRT/vision_rt_common.h"
#include <map>
#include <vector>
#include <thread>
#include <mutex> 
#include <condition_variable>
#include <functional>
#include <memory>
#include <type_traits>
#include "utils/Logger.h"

class VisionRT_Module;

class VisionRT {
public:
    VisionRT();
    ~VisionRT();

    std::shared_ptr<VisionRT_Module> GetModule(const ModuleID& id) const;
    bool RegisterModule(std::shared_ptr<VisionRT_Module> module);
    template<typename ModuleT, typename... Args>
    std::shared_ptr<ModuleT> CreateModule(Args&&... args);
    bool UnregisterModule(const ModuleID& id);
    bool InvokeModule(const ModuleID& id);
    bool TerminateModule(const ModuleID& id, bool join_thread = false);
    bool PauseModule(const ModuleID& id);
    bool ResumeModule(const ModuleID& id);
    ModuleState GetModuleState(const ModuleID& id) const;
    std::vector<ModuleID> ListAllModules() const;
    std::vector<std::pair<ModuleID, ModuleState>> ListModulesWithStates() const;

    bool RegisterResource(const ResourceName& name, std::shared_ptr<void> resource_handle, const std::type_info& type);
    template<typename T>
    bool RegisterResource(const ResourceName& name, std::shared_ptr<T> resource_handle);
    template<typename T, typename... Args>
    std::shared_ptr<T> CreateResource(const ResourceName& name, Args&&... args);
    bool UnregisterResource(const ResourceName& name);

    template<typename T>
    std::shared_ptr<T> RequestResource(const ResourceName& name); // Non-blocking request
    // Non-blocking raw access to a resource item.
    ResourceDataItem GetResourceItem(const ResourceName& name);

    // Blocking wait for a resource to be registered.
    ResourceDataItem WaitForResource(const ResourceName& name,
                                     std::chrono::milliseconds timeout = std::chrono::milliseconds(0)); // 0 for indefinite
    template<typename T>
    std::shared_ptr<T> WaitForResource(const ResourceName& name,
                                       std::chrono::milliseconds timeout = std::chrono::milliseconds(0));

    // Subscribe to resource registration events. Callback receives a snapshot of ResourceDataItem.
    bool SubscribeToResourceRegistration(const ResourceName& name, const ModuleID& subscriber_id,
                                         ResourceEventCallbackRaw callback);
    template<typename T>
    bool SubscribeToResourceRegistration(const ResourceName& name, const ModuleID& subscriber_id,
                                         std::function<void(const ResourceName&, std::shared_ptr<T>)> typed_callback);
    bool UnsubscribeFromResourceRegistration(const ResourceName& name, const ModuleID& subscriber_id);


    bool PublishToWorkspace(const ModuleID& publisher_module_id, const WorkspaceKey& key,
                            std::shared_ptr<void> data, const std::type_info& type);
    template<typename T>
    bool PublishToWorkspace(const ModuleID& publisher_module_id, const WorkspaceKey& key,
                            std::shared_ptr<T> data);
    // Non-blocking get from workspace.
    WorkspaceDataItem GetFromWorkspace(const WorkspaceKey& key);
    template<typename T>
    std::shared_ptr<T> GetFromWorkspace(const WorkspaceKey& key,
                                        ModuleID& out_publisher_id,
                                        std::chrono::system_clock::time_point& out_timestamp);
    bool WorkspaceKeyExists(const WorkspaceKey& key) const;
    void ClearWorkspaceKey(const WorkspaceKey& key);
    void ClearAllWorkspace();

    // Blocking wait for a workspace key to have data.
    WorkspaceDataItem WaitForWorkspaceKey(const WorkspaceKey& key,
                                          std::chrono::milliseconds timeout = std::chrono::milliseconds(0)); // 0 for indefinite
    template<typename T>
    std::shared_ptr<T> WaitForWorkspaceKey(const WorkspaceKey& key,
                                           ModuleID& out_publisher_id,
                                           std::chrono::system_clock::time_point& out_timestamp,
                                           std::chrono::milliseconds timeout = std::chrono::milliseconds(0));

    // Subscribe to workspace data publication/update events. Callback receives a copy of WorkspaceDataItem.
    bool SubscribeToWorkspaceKey(const WorkspaceKey& key, const ModuleID& subscriber_id,
                                 WorkspaceEventCallbackRaw callback);
    template<typename T>
    bool SubscribeToWorkspaceKey(const WorkspaceKey& key, const ModuleID& subscriber_id,
                                 std::function<void(const WorkspaceKey&, std::shared_ptr<T>, const ModuleID&,
                                                    const std::chrono::system_clock::time_point&)> typed_callback);
    bool UnsubscribeFromWorkspaceKey(const WorkspaceKey& key, const ModuleID& subscriber_id);


    VisionRT(const VisionRT&) = delete;
    VisionRT& operator=(const VisionRT&) = delete;
    VisionRT(VisionRT&&) = delete;
    VisionRT& operator=(VisionRT&&) = delete;

private:
    struct ModuleRuntimeInfo {
        std::shared_ptr<VisionRT_Module> module_ptr;
        std::thread module_thread;
        std::atomic<ModuleState> state;

        ModuleRuntimeInfo(std::shared_ptr<VisionRT_Module> ptr)
            : module_ptr(std::move(ptr)), state(ModuleState::IDLE) {}

        ModuleRuntimeInfo(ModuleRuntimeInfo&& other) noexcept
            : module_ptr(std::move(other.module_ptr)),
              module_thread(std::move(other.module_thread)),
              state(other.state.load(std::memory_order_relaxed)) {}

        ModuleRuntimeInfo& operator=(ModuleRuntimeInfo&& other) noexcept {
            if (this != &other) {
                module_ptr = std::move(other.module_ptr);
                module_thread = std::move(other.module_thread);
                state.store(other.state.load(std::memory_order_relaxed), std::memory_order_relaxed);
            }
            return *this;
        }
        ModuleRuntimeInfo(const ModuleRuntimeInfo&) = delete;
        ModuleRuntimeInfo& operator=(const ModuleRuntimeInfo&) = delete;
    };

    struct WaitContext {
        std::mutex mtx;
        std::condition_variable cv;
        // No need for explicit data_ready_flag if predicate always re-checks main store
    };

    void ModuleThreadLifecycle(ModuleID module_id_param);
    void _SetStateForIterator(std::map<ModuleID, ModuleRuntimeInfo>::iterator& it, ModuleState new_state);
    void SetModuleStateAtomically(const ModuleID& id, ModuleState new_state);

    void NotifyWorkspaceUpdateSubscribers(const WorkspaceKey& key, const WorkspaceDataItem& item_snapshot);
    void NotifyResourceRegisteredSubscribers(const ResourceName& name, const ResourceDataItem& resource_snapshot);

    std::map<ModuleID, ModuleRuntimeInfo> _module_registry;
    mutable std::recursive_mutex _module_registry_mutex;

    std::map<ResourceName, ResourceDataItem> _resource_registry;
    mutable std::recursive_mutex _resource_registry_mutex;

    std::map<WorkspaceKey, WorkspaceDataItem> _workspace;
    mutable std::recursive_mutex _workspace_mutex;

    // Event and Waiter Management
    mutable std::recursive_mutex _event_system_mutex; // Protects the maps below

    std::map<WorkspaceKey, std::shared_ptr<WaitContext>> _workspace_key_wait_contexts;
    std::map<WorkspaceKey, std::map<ModuleID, WorkspaceEventCallbackRaw>> _workspace_event_callbacks;

    std::map<ResourceName, std::shared_ptr<WaitContext>> _resource_wait_contexts;
    std::map<ResourceName, std::map<ModuleID, ResourceEventCallbackRaw>> _resource_event_callbacks;

};

template<typename T>
std::shared_ptr<T> VisionRT::RequestResource(const ResourceName& name) {
    ResourceDataItem item = GetResourceItem(name);
    if (!item.resource_ptr) {
        SystemLogger::warning("VisionRT", "Resource not found: " + name);
        return nullptr;
    }
    if (item.type_info == std::type_index(typeid(T))) {
        return std::static_pointer_cast<T>(item.resource_ptr);
    }
    SystemLogger::error("VisionRT", "Type mismatch for resource '" + name +
                        "'. Requested std::shared_ptr<" + std::string(typeid(T).name()) +
                        ">. Stored type: " + std::string(item.type_info.name()));
    return nullptr;
}

template<typename T>
bool VisionRT::RegisterResource(const ResourceName& name, std::shared_ptr<T> resource_handle) {
    std::shared_ptr<void> void_ptr = std::static_pointer_cast<void>(resource_handle);
    return RegisterResource(name, std::move(void_ptr), typeid(T));
}

template<typename T>
std::shared_ptr<T> VisionRT::WaitForResource(const ResourceName& name, std::chrono::milliseconds timeout) {
    ResourceDataItem item = WaitForResource(name, timeout);
    if (item.resource_ptr && item.type_info == std::type_index(typeid(T))) {
        return std::static_pointer_cast<T>(item.resource_ptr);
    }
    return nullptr;
}

template<typename T>
bool VisionRT::SubscribeToResourceRegistration(const ResourceName& name, const ModuleID& subscriber_id,
                                               std::function<void(const ResourceName&, std::shared_ptr<T>)> typed_callback) {
    if (!typed_callback) return false;
    ResourceEventCallbackRaw raw_cb =
        [typed_callback_captured = std::move(typed_callback)](const ResourceName& res_name, const ResourceDataItem& item) {
            if (item.resource_ptr && item.type_info == std::type_index(typeid(T))) {
                try {
                    std::shared_ptr<T> typed = std::static_pointer_cast<T>(item.resource_ptr);
                    typed_callback_captured(res_name, typed);
                } catch (const std::bad_cast& e) {
                    SystemLogger::error("VisionRT", "static_pointer_cast failed for resource '" + res_name + "'. Details: " + e.what());
                }
            }
        };
    return SubscribeToResourceRegistration(name, subscriber_id, std::move(raw_cb));
}

template<typename T>
bool VisionRT::PublishToWorkspace(const ModuleID& publisher_module_id, const WorkspaceKey& key, std::shared_ptr<T> data) {
    std::shared_ptr<void> void_ptr = std::static_pointer_cast<void>(data);
    return PublishToWorkspace(publisher_module_id, key, std::move(void_ptr), typeid(T));
}

template<typename T>
std::shared_ptr<T> VisionRT::GetFromWorkspace(const WorkspaceKey& key, ModuleID& out_publisher_id,
                                              std::chrono::system_clock::time_point& out_timestamp) {
    WorkspaceDataItem item = GetFromWorkspace(key);
    if (item.data_ptr && item.type_info == std::type_index(typeid(T))) {
        out_publisher_id = item.publisher_id;
        out_timestamp = item.last_updated_timestamp;
        return std::static_pointer_cast<T>(item.data_ptr);
    }
    out_publisher_id.clear();
    out_timestamp = {};
    return nullptr;
}

template<typename T>
std::shared_ptr<T> VisionRT::WaitForWorkspaceKey(const WorkspaceKey& key, ModuleID& out_publisher_id,
                                                 std::chrono::system_clock::time_point& out_timestamp,
                                                 std::chrono::milliseconds timeout) {
    WorkspaceDataItem item = WaitForWorkspaceKey(key, timeout);
    if (item.data_ptr && item.type_info == std::type_index(typeid(T))) {
        out_publisher_id = item.publisher_id;
        out_timestamp = item.last_updated_timestamp;
        return std::static_pointer_cast<T>(item.data_ptr);
    }
    out_publisher_id.clear();
    out_timestamp = {};
    return nullptr;
}

template<typename T>
bool VisionRT::SubscribeToWorkspaceKey(const WorkspaceKey& key, const ModuleID& subscriber_id,
                                      std::function<void(const WorkspaceKey&, std::shared_ptr<T>, const ModuleID&,
                                                         const std::chrono::system_clock::time_point&)> typed_callback) {
    if (!typed_callback) return false;
    WorkspaceEventCallbackRaw raw_cb =
        [typed_callback_captured = std::move(typed_callback)](const WorkspaceKey& ws_key, const WorkspaceDataItem& item) {
            if (item.data_ptr && item.type_info == std::type_index(typeid(T))) {
                try {
                    std::shared_ptr<T> typed = std::static_pointer_cast<T>(item.data_ptr);
                    typed_callback_captured(ws_key, typed, item.publisher_id, item.last_updated_timestamp);
                } catch (const std::bad_cast& e) {
                    SystemLogger::error("VisionRT", "static_pointer_cast failed for workspace key '" + ws_key + "'. Details: " + e.what());
                }
            }
        };
    return SubscribeToWorkspaceKey(key, subscriber_id, std::move(raw_cb));
}

template<typename ModuleT, typename... Args>
std::shared_ptr<ModuleT> VisionRT::CreateModule(Args&&... args) {
    static_assert(std::is_base_of<VisionRT_Module, ModuleT>::value,
                  "ModuleT must derive from VisionRT_Module");
    auto module = std::make_shared<ModuleT>(std::forward<Args>(args)...);
    if (RegisterModule(module)) {
        return module;
    }
    return nullptr;
}

template<typename T, typename... Args>
std::shared_ptr<T> VisionRT::CreateResource(const ResourceName& name, Args&&... args) {
    auto resource = std::make_shared<T>(std::forward<Args>(args)...);
    if (RegisterResource(name, resource)) {
        return resource;
    }
    return nullptr;
}

#endif // VISION_RT_H
