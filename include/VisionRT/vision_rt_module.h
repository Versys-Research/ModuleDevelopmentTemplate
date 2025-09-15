#ifndef VISION_RT_MODULE_H
#define VISION_RT_MODULE_H

#include "vision_rt_common.h"
#include "vision_rt.h"
#include <atomic>
#include <string>
#include <memory> // Required for std::enable_shared_from_this
#include <chrono> // For timeouts
#include <functional> // For std::function

// Forward declaration of VisionRT to break circular dependency for template methods
// class VisionRT; 

class VisionRT_Module : public std::enable_shared_from_this<VisionRT_Module> {
public:
    VisionRT_Module(ModuleID id);
    virtual ~VisionRT_Module() = default;

    // --- Lifecycle methods to be implemented by derived modules ---
    virtual bool Setup() = 0; 
    virtual bool Loop() = 0;  
    virtual void Exit() = 0;  

    // --- Getters ---
    const ModuleID& GetID() const;
    ModuleState GetCurrentState() const; 

    // --- Internal methods used by VisionRT to manage the module ---
    void _SetVisionRTManager(VisionRT* manager);
    void _SignalStart();  
    void _SignalStop();         
    bool _ShouldStop() const;   
    void _SetCurrentStateInternal(ModuleState state); 
    ModuleState _GetCurrentStateInternal() const; 

protected:
    ModuleID _id;
    VisionRT* _vision_rt_manager; 
    std::atomic<bool> _should_run_flag;     
    std::atomic<ModuleState> _internal_module_state; 

    // --- Convenience API for modules to interact with VisionRT ---
    void LogD(const std::string& message);
    void LogI(const std::string& message);
    void LogW(const std::string& message);
    void LogE(const std::string& message);

    // Request a resource (non-blocking).
    template<typename T>
    std::shared_ptr<T> RequestResource(const ResourceName& name);
    ResourceDataItem GetRawResource(const ResourceName& name);

    // Wait for a resource to be available (blocking).
    template<typename T>
    std::shared_ptr<T> WaitForResource(const ResourceName& name, 
                                       std::chrono::milliseconds timeout = std::chrono::milliseconds(0));

    // Subscribe to resource registration. The callback provides a typed shared_ptr.
    template<typename T>
    bool SubscribeToResource(const ResourceName& name, 
                             std::function<void(const ResourceName&, std::shared_ptr<T>)> typed_callback);
    bool UnsubscribeFromResource(const ResourceName& name);


    // Publish data to the workspace.
    template<typename T>
    bool PublishToWorkspace(const WorkspaceKey& key, std::shared_ptr<T> data_to_publish);
    
    // Get typed data from workspace (non-blocking). Also returns publisher_id and timestamp.
    template<typename T>
    std::shared_ptr<T> GetFromWorkspace(const WorkspaceKey& key, 
                                        ModuleID& out_publisher_id, 
                                        std::chrono::system_clock::time_point& out_timestamp);
    
    // Get raw WorkspaceDataItem (non-blocking).
    WorkspaceDataItem GetRawFromWorkspace(const WorkspaceKey& key);

    // Wait for workspace data to be available (blocking).
    template<typename T>
    std::shared_ptr<T> WaitForWorkspaceData(const WorkspaceKey& key, 
                                            ModuleID& out_publisher_id, 
                                            std::chrono::system_clock::time_point& out_timestamp,
                                            std::chrono::milliseconds timeout = std::chrono::milliseconds(0));

    // Subscribe to workspace data updates. The callback provides typed data.
    template<typename T>
    bool SubscribeToWorkspaceData(const WorkspaceKey& key,
                                  std::function<void(const WorkspaceKey&, std::shared_ptr<T>, const ModuleID&, const std::chrono::system_clock::time_point&)> typed_callback);
    bool UnsubscribeFromWorkspaceData(const WorkspaceKey& key);


public:
    VisionRT_Module(const VisionRT_Module&) = delete;
    VisionRT_Module& operator=(const VisionRT_Module&) = delete;
    VisionRT_Module(VisionRT_Module&&) = delete;
    VisionRT_Module& operator=(VisionRT_Module&&) = delete;
};





template<typename T>
std::shared_ptr<T> VisionRT_Module::RequestResource(const ResourceName& name) {
    if (_vision_rt_manager) {
        return _vision_rt_manager->RequestResource<T>(name);
    }
    LogE("VisionRT manager not set, cannot request resource: " + name);
    return nullptr;
}

inline ResourceDataItem VisionRT_Module::GetRawResource(const ResourceName& name) {
    if (_vision_rt_manager) {
        return _vision_rt_manager->GetResourceItem(name);
    }
    LogE("VisionRT manager not set, cannot get resource: " + name);
    return {};
}

template<typename T>
std::shared_ptr<T> VisionRT_Module::WaitForResource(const ResourceName& name, std::chrono::milliseconds timeout) {
    if (!_vision_rt_manager) {
        LogE("VisionRT manager not set, cannot wait for resource: " + name);
        return nullptr;
    }
    return _vision_rt_manager->WaitForResource<T>(name, timeout);
}

template<typename T>
bool VisionRT_Module::SubscribeToResource(const ResourceName& name, 
                                          std::function<void(const ResourceName&, std::shared_ptr<T>)> typed_callback) {
    if (!_vision_rt_manager) {
        LogE("VisionRT manager not set, cannot subscribe to resource: " + name);
        return false;
    }
    if (!typed_callback) {
        LogE("SubscribeToResource: Null typed_callback provided for resource '" + name + "'.");
        return false;
    }
    return _vision_rt_manager->SubscribeToResourceRegistration<T>(name, _id, std::move(typed_callback));
}

template<typename T>
bool VisionRT_Module::PublishToWorkspace(const WorkspaceKey& key, std::shared_ptr<T> data_to_publish) {
    if (_vision_rt_manager) {
        return _vision_rt_manager->PublishToWorkspace(this->_id, key, std::move(data_to_publish));
    }
    LogE("VisionRT manager not set, cannot publish to workspace key: " + key);
    return false;
}

template<typename T>
std::shared_ptr<T> VisionRT_Module::GetFromWorkspace(
    const WorkspaceKey& key, 
    ModuleID& out_publisher_id,
    std::chrono::system_clock::time_point& out_timestamp) {
    if (_vision_rt_manager) {
        return _vision_rt_manager->GetFromWorkspace<T>(key, out_publisher_id, out_timestamp);
    }
    LogE("VisionRT manager not set, cannot get from workspace key: " + key);
    out_publisher_id.clear();
    out_timestamp = {};
    return nullptr;
}

template<typename T>
std::shared_ptr<T> VisionRT_Module::WaitForWorkspaceData(
    const WorkspaceKey& key, 
    ModuleID& out_publisher_id,
    std::chrono::system_clock::time_point& out_timestamp,
    std::chrono::milliseconds timeout) {
    if (!_vision_rt_manager) {
        LogE("VisionRT manager not set, cannot wait for workspace data: " + key);
        out_publisher_id.clear();
        out_timestamp = {};
        return nullptr;
    }
    return _vision_rt_manager->WaitForWorkspaceKey<T>(key, out_publisher_id, out_timestamp, timeout);
}

template<typename T>
bool VisionRT_Module::SubscribeToWorkspaceData(
    const WorkspaceKey& key,
    std::function<void(const WorkspaceKey&, std::shared_ptr<T>, const ModuleID&, const std::chrono::system_clock::time_point&)> typed_callback) {
    
    if (!_vision_rt_manager) {
        LogE("VisionRT manager not set, cannot subscribe to workspace key: " + key);
        return false;
    }
    if (!typed_callback) {
        LogE("SubscribeToWorkspaceData: Null typed_callback provided for key '" + key + "'.");
        return false;
    }
    return _vision_rt_manager->SubscribeToWorkspaceKey<T>(key, _id, std::move(typed_callback));
}

#endif // VISION_RT_MODULE_H
