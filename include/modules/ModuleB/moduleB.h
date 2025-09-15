#ifndef MODULEB_H
#define MODULEB_H

#include "VisionRT/vision_rt_module.h"
#include <string>

class ModuleB : public VisionRT_Module {
public:
    ModuleB(const std::string& moduleName, const std::string& moduleVersion);
    ~ModuleB();

    bool Setup() override;
    bool Loop() override;
    void Exit() override;

    private:
    // nothing

};

#endif // MODULEB_H
