#include "SD_intf.h"
#include "IOManagement.h"

#include <esp_rom_gpio.h>
#include <ff.h>
#include <soc/gpio_sig_map.h>
#include <stdint.h>

#include <zephyr/fs/fs.h>
#include <zephyr/logging/log.h>
#include <zephyr/storage/disk_access.h>

LOG_MODULE_REGISTER(SD_intf, LOG_LEVEL_INF);

#define BYTES_PER_MB    (1024 * 1024)
#define MAX_SDSC_MB     2048
#define GPIO1_FIRST_PIN 32

struct SdSlot {
    const char *diskName;
    const char *mountPoint;
    FATFS fatFilesystem;
    struct fs_mount_t mount;
};

static SdSlot holderSlot = {"SD", "/SD:"};
static SdSlot tftSlot = {"SD2", "/SD2:"};
static const char *mountedPath = nullptr;

static void connectCardDetectToSdController() {
    const bool invertBecauseControllerExpectsLowWhenPresent = true;
    esp_rom_gpio_connect_in_signal(GPIO1_FIRST_PIN + SD_DETECT.pin, HOST_CARD_DETECT_N_2_IDX,
                                   invertBecauseControllerExpectsLowWhenPresent);
}

static void printSdCardInfo(const SdSlot &slot) {
    uint32_t sectorCount = 0;
    uint32_t sectorSize = 0;
    disk_access_ioctl(slot.diskName, DISK_IOCTL_GET_SECTOR_COUNT, &sectorCount);
    disk_access_ioctl(slot.diskName, DISK_IOCTL_GET_SECTOR_SIZE, &sectorSize);

    const uint32_t cardSizeMb = (uint64_t)sectorCount * sectorSize / BYTES_PER_MB;
    LOG_INF("SD card type: %s", cardSizeMb > MAX_SDSC_MB ? "SDHC" : "SDSC");
    LOG_INF("SD card size: %u MB", cardSizeMb);
}

static int mountSdCard(SdSlot &slot) {
    slot.mount.type = FS_FATFS;
    slot.mount.mnt_point = slot.mountPoint;
    slot.mount.fs_data = &slot.fatFilesystem;
    slot.mount.storage_dev = (void *)slot.diskName;

    const int error = fs_mount(&slot.mount);
    if (error) {
        LOG_ERR("Card mount failed at %s: %d", slot.mountPoint, error);
        return error;
    }

    mountedPath = slot.mountPoint;
    printSdCardInfo(slot);
    return 0;
}

int mountHolderSdCard() {
    connectCardDetectToSdController();
    return mountSdCard(holderSlot);
}

int mountTftSdCard() {
    return mountSdCard(tftSlot);
}

const char *getSdMountPoint() {
    return mountedPath;
}
