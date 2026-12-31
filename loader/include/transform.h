#ifndef LOADER_TRANSFORM_H
#define LOADER_TRANSFORM_H


#include <device.h>


#ifdef __cplusplus
extern "C" {
#endif


bool Create_Transform_Device(Disk_Device* device, Disk_SectorSize targetSectorSize, bool takeOwnership, Disk_Device* outDevice);


#ifdef __cplusplus
}
#endif

#endif
