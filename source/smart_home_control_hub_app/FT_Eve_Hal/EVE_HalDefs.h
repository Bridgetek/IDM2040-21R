/**
 * @file EVE_HalDefs.h
 * @brief Eve_Hal framework APIs
 *
 *  This file defines the generic APIs of phost access layer for the FT800 or EVE compatible silicon.
 *  Application shall access FT800 or EVE resources over these APIs,regardless of I2C or SPI protocol.
 *  In addition, there are some helper functions defined for FT800 coprocessor engine as well as phost commands.
 *
 * @author Bridgetek
 *
 * @date 2018
 *
 * MIT License
 *
 * Copyright (c) 2019-2026 Bridgetek Pte Ltd (BRTChip)
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#ifndef EVE_HAL_DEFS__H
#define EVE_HAL_DEFS__H
#include "EVE_GpuTypes.h"


/**********
** ENUMS **
**********/

typedef enum EVE_MODE_T
{
	EVE_MODE_UNKNOWN = 0,
	EVE_MODE_I2C,
	EVE_MODE_SPI,
} EVE_MODE_T;

typedef enum EVE_STATUS_T
{
	EVE_STATUS_CLOSED = 0,
	EVE_STATUS_OPENED,
	EVE_STATUS_READING,
	EVE_STATUS_WRITING,
	EVE_STATUS_ERROR,
} EVE_STATUS_T;

typedef enum EVE_TRANSFER_T
{
	EVE_TRANSFER_NONE = 0,
	EVE_TRANSFER_READ,
	EVE_TRANSFER_WRITE,
} EVE_TRANSFER_T;

typedef enum EVE_CHIPID_T
{
	EVE_CHIPID_FT800 = EVE_FT800,
	EVE_CHIPID_FT801 = EVE_FT801,
	EVE_CHIPID_FT810 = EVE_FT810,
	EVE_CHIPID_FT811 = EVE_FT811,
	EVE_CHIPID_FT812 = EVE_FT812,
	EVE_CHIPID_FT813 = EVE_FT813,
	EVE_CHIPID_BT880 = EVE_BT880,
	EVE_CHIPID_BT881 = EVE_BT881,
	EVE_CHIPID_BT882 = EVE_BT882,
	EVE_CHIPID_BT883 = EVE_BT883,
	EVE_CHIPID_BT815 = EVE_BT815,
	EVE_CHIPID_BT816 = EVE_BT816,
	EVE_CHIPID_BT817 = EVE_BT817,
	EVE_CHIPID_BT818 = EVE_BT818,
	EVE_CHIPID_BT820 = EVE_BT820,
} EVE_CHIPID_T;

#define RAM_ERR_REPORT_MAX 128

/************
** STRUCTS **
************/

typedef struct EVE_HalContext EVE_HalContext;
typedef bool (*EVE_Callback)(EVE_HalContext *phost);

/* Hook into coprocessor commands. Return 1 to abort the command. Useful for an optimization routine */
typedef int (*EVE_CoCmdHook)(EVE_HalContext *phost, uint32_t cmd, uint32_t state);
/* Hook into coprocessor reset */
typedef void (*EVE_ResetCallback)(EVE_HalContext *phost, bool fault);


typedef enum EVE_HOST_T
{
	EVE_HOST_UNKNOWN = 0,
	EVE_HOST_BT8XXEMU,
	EVE_HOST_FT4222,
	EVE_HOST_MPSSE,
	EVE_HOST_EMBEDDED,

	EVE_HOST_NB
} EVE_HOST_T;

typedef struct EVE_DeviceInfo
{
	char DisplayName[256];
	char SerialNumber[16];
	EVE_HOST_T Host;
	bool Opened;

} EVE_DeviceInfo;

/* Handle to track asynchronous coprocessor reads */
typedef struct EVE_CmdPromise
{
	uint32_t Idx : 8;
	uint32_t Seq : 24;
} EVE_CmdPromise;

#define EVE_CMD_PROMISE_SEQ_MASK (0xFFFFFF) /* 24 bits, looping */
#define EVE_CMD_PROMISE_SEQ_INVALID (0) /* sequence 0 is always treated as invalid */

/* Synchronization marker handle */
typedef uint32_t EVE_CmdSync;
#define EVE_CMD_SYNC_INVALID (0)

/* Signed difference for wraparound-safe comparison */
#define EVE_CMD_SYNC_DIFF(a, b) ((int32_t)((a) - (b)))

/* a <= b in circular space */
#define EVE_CMD_SYNC_LE(a, b) (EVE_CMD_SYNC_DIFF((a), (b)) <= 0)

/* a < b in circular space */
#define EVE_CMD_SYNC_LT(a, b) (EVE_CMD_SYNC_DIFF((a), (b)) < 0)

/* Maximum distance between Completed and Reset (1/4 of range) */
#define EVE_CMD_SYNC_MAX_RESET_LAG ((uint32_t)0x40000000)

/*
Adjust simultaneously tracked reads as necessary, limited by host memory.
~~In case the HAL runs out of read handles it'll wait for the coprocessor to finish processing.~~
For re-using slots, HAL runs over the slot array first to find the next available slots in a round-robin fashion.
Anytime an slot is found that hasn't been consumed yet but has already finished processing, Skip count is increased.
Slots expire once skip limit is reached so we do not leak resources.
*/
#ifndef EVE_CMD_ASYNC_MAX
#define EVE_CMD_ASYNC_MAX (16) /* Value must be power-of-two */
#endif
#define EVE_CMD_ASYNC_MASK (EVE_CMD_ASYNC_MAX - 1)

#define EVE_CMD_PROMISE_INIT                           \
	{                                                  \
		EVE_CMD_ASYNC_MAX, EVE_CMD_PROMISE_SEQ_INVALID \
	}
#define EVE_CMD_PROMISE_INVALID (EVE_CmdPromise) EVE_CMD_PROMISE_INIT

#define EVE_CMD_ASYNC_SKIP_LIMIT (32) /* If a processed slot has been passed over for re-use multiple times without being consumed, it'll expire */
/* In case all slots are in use, HAL will expire whichever first one has the highest Skip count */

/* Async slot flags */
#define EVE_CMD_ASYNC_FLAG_SYNC (0x01) /* Sync marker: Value contains EVE_CmdSync, auto-free on completion */

/* State */
typedef struct EVE_CmdAsyncState
{
	uint32_t Status : 8;
	uint32_t Seq : 24; /* Promise sequence validation (24-bit, wrapping) */
	uint32_t Value; /* Read value, OR SyncId when FLAG_SYNC is set */
	uint16_t Addr; /* Command buffer address to track */
	uint8_t Skip; /* Times slot reuse was skipped */
	uint8_t Flags; /* EVE_CMD_ASYNC_FLAG_* */
} EVE_CmdAsyncState;

/* Status enum */
typedef enum EVE_CMD_ASYNC_STATUS
{
	EVE_CMD_ASYNC_STATUS_FREE = 0, /* Read slot is unused. Slots revert to this state immediately upon successful read-out. Internal state, not a return value */
	EVE_CMD_ASYNC_STATUS_FAILED = 128, /* All final failed states have this bit flagged, can check `& EVE_CMD_ASYNC_STATUS_FAILED` on any status */
	EVE_CMD_ASYNC_STATUS_WAITING = 1, /* Address is set, waiting for coprocessor to process past address */
	EVE_CMD_ASYNC_STATUS_READY = 2, /* Value has been read from the coprocessor */
	EVE_CMD_ASYNC_STATUS_FAULT = (4 | EVE_CMD_ASYNC_STATUS_FAILED), /* Coprocessor fault was flagged, and/or was reset. This may be due to a previous command that failed! */
	EVE_CMD_ASYNC_STATUS_UNINIT = (8 | EVE_CMD_ASYNC_STATUS_FAILED), /* Read was attempted after coprocessor reset but before tracking initialized. This is always due to a previous command that failed */
	EVE_CMD_ASYNC_STATUS_CLEARED = (16 | EVE_CMD_ASYNC_STATUS_FAILED), /* Coprocessor state was cleared due to user writes (e.g. by EVE_Cmd_restore) */
	EVE_CMD_ASYNC_STATUS_EXPIRED = (256 | EVE_CMD_ASYNC_STATUS_FAILED), /* Return value only, sequence mismatches with handle or slot is free, read no longer valid */
	EVE_CMD_ASYNC_STATUS_INVALID = (512 | EVE_CMD_ASYNC_STATUS_FAILED), /* The given handle is not a valid handle */
	EVE_CMD_ASYNC_STATUS_CONSUMED = (1024 | EVE_CMD_ASYNC_STATUS_FAILED), /* The promise was consumed while waiting for it */
	EVE_CMD_ASYNC_STATUS_RESET = (2048 | EVE_CMD_ASYNC_STATUS_FAILED), /* Sync marker was invalidated due to coprocessor reset or fault */
} EVE_CMD_ASYNC_STATUS;

/* Use these for convenience */
#define EVE_CMD_ASYNC_STATUS_IS_SUCCESS(status) (status == EVE_CMD_ASYNC_STATUS_READY)
#define EVE_CMD_ASYNC_STATUS_IS_FAILED(status) ((status & EVE_CMD_ASYNC_STATUS_FAILED) != 0)
#define EVE_CMD_ASYNC_STATUS_IS_WAITING(status) (!EVE_CMD_ASYNC_STATUS_IS_SUCCESS(status) && !EVE_CMD_ASYNC_STATUS_IS_FAILED(status))

/* Hal parameters */
typedef struct EVE_HalParameters
{
	void *UserContext;

	/* Called anytime the code is waiting during CMD write. Return false to abort wait */
	EVE_Callback CbCmdWait;





	uint32_t DeviceIdx;
	uint8_t SpiCsPin; /* SPI chip select number of FT8XX chip */

	uint8_t SpiSckPin;
	uint8_t SpiMosiPin;
	uint8_t SpiMisoPin;

	uint8_t PowerDownPin; /* FT8XX power down pin number */


} EVE_HalParameters;

#define EVE_DL_STATE phost->DlState[phost->DlStateIndex]
typedef struct EVE_HalDlState
{
	/* Keep to a minimum */
#if (EVE_DL_OPTIMIZE)
	uint32_t ColorRGB;
	int16_t LineWidth;
	int16_t PointSize;
#endif
	int16_t VertexTranslateX;
	int16_t VertexTranslateY;
#if (EVE_DL_CACHE_SCISSOR)
	uint16_t ScissorX;
	uint16_t ScissorY;
	uint16_t ScissorWidth;
	uint16_t ScissorHeight;
#endif
#if (EVE_DL_OPTIMIZE)
	uint8_t ColorA;
	uint8_t Handle; /* Current handle */
	uint8_t Cell; /* Current cell */
#endif
	uint8_t VertexFormat; /* Current vertex format */
#if (EVE_DL_OPTIMIZE)
	bool BitmapTransform; /* BitmapTransform other than default is set */
#endif
} EVE_HalDlState;

typedef struct EVE_HalContext
{
	/* Pointer to user context */
	void *UserContext;

	/* Pointer to a support library context (e.g. ESD Framework context) */
	void *LibraryContext;

	/* Called anytime the code is waiting during CMD write. Return false to abort wait */
	EVE_Callback CbCmdWait;
	/* Callback hook called anytime the coprocessor is reset through the EVE_Util interface */
	EVE_ResetCallback CbCoprocessorReset;

#if EVE_CMD_HOOKS
	/* Hook into coprocessor commands. Called when EVE_CoCmd interface is used. Return 1 to abort the command. Useful for an optimization routine */
	EVE_CoCmdHook CoCmdHook;
#endif

	EVE_STATUS_T Status;



	/** REG_PCLK value. On BT82X this refers to REG_SO_EN and is either 1 or 0.
	When this value equals 0, there is no display output */
	uint8_t PCLK;

	/* User space width and height,
	based on REG_HSIZE, REG_VSIZE and REG_ROTATE */
	uint32_t Width;
	uint32_t Height;

	/* Handles to external context */
	void *SpiPort; /* SPI port */

	EVE_SPI_CHANNELS_T SpiChannels; /* Variable to contain single/dual/quad channels */
	uint8_t SpiDummyBytes; /* Number of dummy bytes as 1 or 2 for SPI read */

	uint8_t SpiCsPin; /* SPI chip select number of FT8XX chip */
	uint8_t SpiSckPin;
	uint8_t SpiMosiPin;
	uint8_t SpiMisoPin;
	uint8_t PowerDownPin; /* FT8XX power down pin number */


	/* Write buffer to optimize writes into larger batches */


	/* Buffer cmd smaller than a full cmd command */
	uint8_t CmdBuffer[4];
	uint8_t CmdBufferIndex;

	uint16_t CmdSpace; /* Free space, cached value */
	uint16_t CmdWp; /* Write pointer, only valid when CMDB is not used */

	/* Media FIFO state */

	/* Display list optimization and compatibility caches */
	EVE_HalDlState DlState[EVE_DL_STATE_STACK_SIZE];
	uint8_t DlStateIndex;
#if (EVE_DL_OPTIMIZE)
	uint8_t DlPrimitive;
	uint32_t CoFgColor;
	uint32_t CoBgColor;
	bool CoBitmapTransform; /* BitmapTransform other than identity is set on the coprocessor */
#endif



	/* When set, the coprocessor-fault debug error overlay (debug builds) is skipped; the fault is
	 * handled by the application (e.g. ESD's immediate isolated-load-fault reset). */
	bool SuppressErrorOverlay;

#if defined(_DEBUG)
	bool DebugMessageVisible;
	uint8_t DebugBackup[RAM_ERR_REPORT_MAX];
#endif

	/* Buffer for asynchronous read from coprocessor to avoid host wait */
	EVE_CmdAsyncState CmdAsyncState[EVE_CMD_ASYNC_MAX];
	uint16_t CmdAsyncRpLast; /* Last cmd read buffer processed */
	uint8_t CmdAsyncSlot; /* Next read slot to use */

	/* TODO: Another uint8_t[EVE_CMD_ASYNC_MAX] array to sort the read-outs more efficiently (so we don't need to loop)? (round-robin index of waiting slots) */
	uint8_t CmdAsyncWaiting[EVE_CMD_ASYNC_MAX];
	uint8_t CmdAsyncWaitingWp;
	uint8_t CmdAsyncWaitingRp;
	bool CmdAsyncPumpIdle;

	/* Synchronization marker tracking */
	uint32_t CmdSyncNext; /* Next sync ID to assign (starts at 1) */
	uint32_t CmdSyncCompleted; /* Highest completed sync ID */
	uint32_t CmdSyncReset; /* Sync IDs <= this were invalidated by reset */
	EVE_CmdPromise CmdSyncLastPromise; /* Promise for most recent pending sync */
	EVE_CmdSync CmdSyncLastId; /* SyncId associated with last promise */

#if 0
	/* For synchronizing with the render engine we track a sentinel value in graphics RAM through the coprocessor.
	We use CMD_WRITE to write to RAM_G after a CMD_GRAPHICSFINISH or after any large asset copy. Then increment the counter.
	Tasks can then simply read the counter from RAM_G to check if they finished yet on hardware without directly waiting on the coprocessor. */
	/* TODO: Maybe move this to HAL? */
	int32_t CoSyncWrite; /* This is the last value that was written through the coprocessor for synchronization */
	int32_t CoSyncRead; /* This is the last value that was read from RAM_G */
	int32_t CoSyncReset; /* On coprocessor reset, this is the new starting write value. Any tasks before this may have failed */
#endif

	/* Status flags */
	bool CmdFunc; /* Flagged while transfer to cmd is kept open */
	bool CmdFault; /* Flagged when coprocessor is in fault mode and needs to be reset */
	bool CmdWaiting; /* Flagged while waiting for CMD write (to check during any function that may be called by CbCmdWait) */

	/* Cached options of the most recently issued CMD_LOADIMAGE. The pre-BT817
	 * format readback in EVE_CoCmd_getImage_format uses this to derive the
	 * JPEG output format (OPT_TRUECOLOR=ARGB8, OPT_YCBCR=YCBCR, OPT_MONO=L8,
	 * else RGB565) — cheaper and safer than reading the chip's undocumented
	 * internal JPEG-decoder register (which doesn't exist on FT800 anyway). */
	uint32_t LastLoadImageOptions;

} EVE_HalContext;

typedef struct EVE_HalPlatform
{
	uint32_t OpenedDevices;

} EVE_HalPlatform;

/**********
** PATCH **
**********/

/* Bitmask of coprocessor firmware patches reported loaded by the BT820 patch
 * report (read from RAM_HIMEM after CMD_LOADPATCH). The report is a ';'-
 * separated list "<name>;<base-version>;<patch-id-1>;<patch-id-2>;..."; each
 * patch-id is a fixed prefix followed by its own version (e.g. "qa-0.1",
 * "blur-1.1"). EVE_Hal_parsePatchReport scans it once at boot and records one
 * bit per recognized patch on phost->PatchMask. */
typedef enum EVE_PatchFlag
{
	EVE_PATCH_FLAG_BASE         = 1u << 0,
	EVE_PATCH_FLAG_BLUR         = 1u << 1,
	EVE_PATCH_FLAG_DIALOGS      = 1u << 2,
	EVE_PATCH_FLAG_FEEDBACKICON = 1u << 3,
	EVE_PATCH_FLAG_FSSNAPSHOT   = 1u << 4,
	EVE_PATCH_FLAG_FSWRITE      = 1u << 5,
	EVE_PATCH_FLAG_KEYBOARD     = 1u << 6,
	EVE_PATCH_FLAG_LEDS         = 1u << 7,
	EVE_PATCH_FLAG_LVDS         = 1u << 8,
	EVE_PATCH_FLAG_MEMORY       = 1u << 9,
	EVE_PATCH_FLAG_NAND         = 1u << 10,
	EVE_PATCH_FLAG_PLOTGRAPH    = 1u << 11,
	EVE_PATCH_FLAG_QUERY        = 1u << 12,
	EVE_PATCH_FLAG_SEVENSEG     = 1u << 13,
	EVE_PATCH_FLAG_TEXTANGLE    = 1u << 14,
	EVE_PATCH_FLAG_TEXTSCALE    = 1u << 15,
	EVE_PATCH_FLAG_TEXTTICKER   = 1u << 16,
	EVE_PATCH_FLAG_TOUCH        = 1u << 17,
} EVE_PatchFlag;

/* Encode "major.minor[.revision]" for plain integer comparison, e.g.
 *     if (phost->PatchBaseVersion < EVE_PATCH_BASE_VERSION(1, 7, 0)) ... */
#define EVE_PATCH_BASE_VERSION(major, minor, revision) \
	(((uint32_t)(major) << 16) | ((uint32_t)(minor) << 8) | (uint32_t)(revision))


#define EVE_Hal_hasPatch(phost, patchFlags) ((void)(phost), (void)(patchFlags), false)


/*********
** INIT **
*********/

/* Initialize HAL platform */
EVE_HAL_EXPORT EVE_HalPlatform *EVE_Hal_initialize();

/* Release HAL platform */
EVE_HAL_EXPORT void EVE_Hal_release();

/* List the available devices */
EVE_HAL_EXPORT size_t EVE_Hal_list();

/* Get info of the specified device. Devices of type EVE_HOST_UNKNOWN should be ignored */
EVE_HAL_EXPORT void EVE_Hal_info(EVE_DeviceInfo *deviceInfo, size_t deviceIdx);

/* Check whether the context is the specified device */
EVE_HAL_EXPORT bool EVE_Hal_isDevice(EVE_HalContext *phost, size_t deviceIdx);

/* Get the default configuration parameters */
EVE_HAL_EXPORT void EVE_Hal_defaults(EVE_HalParameters *parameters);

/* Get the default configuration parameters.
Use `deviceIdx` to choose the connected device, or set to -1 to get the first available device. */
EVE_HAL_EXPORT void EVE_Hal_defaultsEx(EVE_HalParameters *parameters, size_t deviceIdx);

/* Opens a new HAL context using the specified parameters */
EVE_HAL_EXPORT bool EVE_Hal_open(EVE_HalContext *phost, const EVE_HalParameters *parameters);

/* Close a HAL context */
EVE_HAL_EXPORT void EVE_Hal_close(EVE_HalContext *phost);

/* Idle. Call regularly to update frequently changing internal state.
This is also called while waiting for cmd, in addition to the user idle callback */
EVE_HAL_EXPORT void EVE_Hal_idle(EVE_HalContext *phost);

/*************
** TRANSFER **
*************/

EVE_HAL_EXPORT void EVE_Hal_startTransfer(EVE_HalContext *phost, EVE_TRANSFER_T rw, uint32_t addr);
EVE_HAL_EXPORT uint8_t EVE_Hal_transfer8(EVE_HalContext *phost, uint8_t value);
EVE_HAL_EXPORT uint16_t EVE_Hal_transfer16(EVE_HalContext *phost, uint16_t value);
EVE_HAL_EXPORT uint32_t EVE_Hal_transfer32(EVE_HalContext *phost, uint32_t value);
EVE_HAL_EXPORT void EVE_Hal_transferMem(EVE_HalContext *phost, uint8_t *result, const uint8_t *buffer, uint32_t size);
EVE_HAL_EXPORT void EVE_Hal_transferProgMem(EVE_HalContext *phost, uint8_t *result, eve_progmem_const uint8_t *buffer, uint32_t size);
EVE_HAL_EXPORT uint32_t EVE_Hal_transferString(EVE_HalContext *phost, const char *str, uint32_t index, uint32_t size, uint32_t padMask);
/** End data transfer. When writing to BT82XX, any writes not aligned to 4 bytes will be padded here */
EVE_HAL_EXPORT void EVE_Hal_endTransfer(EVE_HalContext *phost);

/* Flush any pending write transfers */
EVE_HAL_EXPORT void EVE_Hal_flush(EVE_HalContext *phost);

/*********************
** TRANSFER HELPERS **
*********************/

EVE_HAL_EXPORT uint8_t EVE_Hal_rd8(EVE_HalContext *phost, uint32_t addr);
EVE_HAL_EXPORT uint16_t EVE_Hal_rd16(EVE_HalContext *phost, uint32_t addr);
EVE_HAL_EXPORT uint32_t EVE_Hal_rd32(EVE_HalContext *phost, uint32_t addr);
EVE_HAL_EXPORT void EVE_Hal_rdMem(EVE_HalContext *phost, uint8_t *result, uint32_t addr, uint32_t size);

EVE_HAL_EXPORT void EVE_Hal_wr8(EVE_HalContext *phost, uint32_t addr, uint8_t v);
EVE_HAL_EXPORT void EVE_Hal_wr16(EVE_HalContext *phost, uint32_t addr, uint16_t v);
EVE_HAL_EXPORT void EVE_Hal_wr32(EVE_HalContext *phost, uint32_t addr, uint32_t v);
EVE_HAL_EXPORT void EVE_Hal_wrMem(EVE_HalContext *phost, uint32_t addr, const uint8_t *buffer, uint32_t size);
EVE_HAL_EXPORT void EVE_Hal_wrProgMem(EVE_HalContext *phost, uint32_t addr, eve_progmem_const uint8_t *buffer, uint32_t size);
EVE_HAL_EXPORT void EVE_Hal_wrString(EVE_HalContext *phost, uint32_t addr, const char *str, uint32_t index, uint32_t size, uint32_t padMask);

/** Address for ROM font 16 to 34 */
EVE_HAL_EXPORT uint32_t EVE_Hal_romFontAddress(EVE_HalContext *phost, uint32_t romFont);

/*********
** CAPS **
*********/

/** Screen based on chip id. This function compiles as a constant on single supported chipid target */
static inline bool EVE_Hal_isScreenCapacitive(EVE_HalContext *phost)
{
	/* TODO_BT820: Based on selected EXTENDED mode, that is, single/multi-touch? */
	return (EVE_CHIPID == EVE_BT820) || (EVE_CHIPID & 0x01) == 0x01;
}

/** Screen based on chip id. This function compiles as a constant on single supported chipid target */
static inline bool EVE_Hal_isScreenResistive(EVE_HalContext *phost)
{
	/* TODO_BT820: Based on selected EXTENDED mode, that is, single/multi-touch? */
	return (EVE_CHIPID == EVE_BT820) || (EVE_CHIPID & 0x01) != 0x01;
}

/**
 * Request CMD_FENCE to be emitted before the next CMD_SWAP, ensuring that
 * all outstanding RAM_G writes (host or coprocessor) are visible to the
 * graphics engine when the new display list starts rendering.
 *
 * Call this after any direct or coprocessor write to RAM_G whose contents
 * will be consumed by the graphics engine in the upcoming frame (layer
 * uploads, image decode/load, shadow textures, gradient bitmaps, glyph
 * uploads, etc.). Idempotent; the flag is cleared automatically when
 * CMD_SWAP emits the fence.
 *
 * No-op on chips older than BT820.
 */
static inline void EVE_Hal_requestFenceBeforeSwap(EVE_HalContext *phost)
{
	(void)phost;
}

/** PCLK derived from REG_PCLK_FREQ register */
static inline bool EVE_Hal_supportHsf(EVE_HalContext *phost)
{
	return false;
}

static inline bool EVE_Hal_supportFlash(EVE_HalContext *phost)
{
	return false;
}

static inline bool EVE_Hal_supportCmdB(EVE_HalContext *phost)
{
	return false;
}

static inline bool EVE_Hal_supportMediaFifo(EVE_HalContext *phost)
{
	return false;
}

static inline bool EVE_Hal_supportVideo(EVE_HalContext *phost)
{
	return false;
}

static inline bool EVE_Hal_supportLargeFont(EVE_HalContext *phost)
{
	return false;
}

static inline bool EVE_Hal_supportDdr(EVE_HalContext *phost)
{
	return false;
}

static inline bool EVE_Hal_supportRenderTarget(EVE_HalContext *phost)
{
	return false;
}

static inline bool EVE_Hal_supportLvds(EVE_HalContext *phost)
{
	return false;
}

static inline bool EVE_Hal_supportSdCard(EVE_HalContext *phost)
{
	return false;
}

static inline bool EVE_Hal_supportFontsExt2(EVE_HalContext *phost)
{
	return false;
}

/** Include the EVE generation in the chip ID value to simplify feature set comparisons (BT880 support) */
static inline EVE_CHIPID_T EVE_extendedChipId(int chipId)
{
	switch (chipId & 0xFFFF)
	{
	case EVE_FT800 & 0xFFFF:
	case EVE_FT801 & 0xFFFF:
		return (EVE_CHIPID_T)((chipId & 0xFFFF) | 0x10000);
	case EVE_FT810 & 0xFFFF:
	case EVE_FT811 & 0xFFFF:
	case EVE_FT812 & 0xFFFF:
	case EVE_FT813 & 0xFFFF:
	case EVE_BT880 & 0xFFFF:
	case EVE_BT881 & 0xFFFF:
	case EVE_BT882 & 0xFFFF:
	case EVE_BT883 & 0xFFFF:
		return (EVE_CHIPID_T)((chipId & 0xFFFF) | 0x20000);
	case EVE_BT815 & 0xFFFF:
	case EVE_BT816 & 0xFFFF:
		return (EVE_CHIPID_T)((chipId & 0xFFFF) | 0x30000);
	case EVE_BT817 & 0xFFFF:
	case EVE_BT818 & 0xFFFF:
		return (EVE_CHIPID_T)((chipId & 0xFFFF) | 0x40000);
	case EVE_BT820 & 0xFFFF:
		return (EVE_CHIPID_T)((chipId & 0xFFFF) | 0x50000);
	default:
		break;
	}
	return (EVE_CHIPID_T)(chipId & 0xFFFF);
}

/** Remove EVE generation from the chip ID */
static inline int EVE_shortChipId(EVE_CHIPID_T chipId)
{
	return chipId & 0xFFFF;
}

static inline int EVE_gen(EVE_CHIPID_T chipId)
{
	switch (chipId)
	{
	case EVE_FT800:
	case EVE_FT801:
		return EVE1;
	case EVE_FT810:
	case EVE_FT811:
	case EVE_FT812:
	case EVE_FT813:
	case EVE_BT880:
	case EVE_BT881:
	case EVE_BT882:
	case EVE_BT883:
		return EVE2;
	case EVE_BT815:
	case EVE_BT816:
		return EVE3;
	case EVE_BT817:
	case EVE_BT818:
		return EVE4;
	case EVE_BT820:
		return EVE5;
	default:
		break;
	}
	return 0;
}

/************
** UTILITY **
************/

/** Send a 3byte command to the phost */
EVE_HAL_EXPORT void EVE_Hal_hostCommand(EVE_HalContext *phost, uint8_t cmd);

/** Send a 3byte command to the phost */
EVE_HAL_EXPORT void EVE_Hal_hostCommandExt3(EVE_HalContext *phost, uint32_t cmd);

/** Send a 5byte host command, applicable to BT82X series. First byte is always 0xFF, except for ACTIVE where it's 0x00 */
EVE_HAL_EXPORT void EVE_Hal_hostCommand5(EVE_HalContext *phost, EVE_82X_SPI_COMMANDS_T cmd, uint8_t param0, uint8_t param1, uint8_t param2);

/** Toggle PD_N pin of FT800 board for a power cycle. Returns false on failure */
EVE_HAL_EXPORT bool EVE_Hal_powerCycle(EVE_HalContext *phost, bool up);

/** Switch EVE to different SPI channel mode */
EVE_HAL_EXPORT void EVE_Hal_setSPI(EVE_HalContext *phost, EVE_SPI_CHANNELS_T numchnls, uint8_t numdummy);

/** Restore platform to previously configured EVE SPI channel mode */
EVE_HAL_EXPORT void EVE_Hal_restoreSPI(EVE_HalContext *phost);

EVE_HAL_EXPORT uint32_t EVE_Hal_currentFrequency(EVE_HalContext *phost);

#if EVE_SUPPORT_CHIPID_TO(EVE_BT820)
EVE_HAL_EXPORT int32_t EVE_Hal_clockTrimming(EVE_HalContext *phost, uint32_t lowFreq);
#endif

/*********
** HOST **
*********/

#if EVE_SUPPORT_CHIPID_TO(EVE_BT820)
EVE_HAL_EXPORT void EVE_Host_clockSelect(EVE_HalContext *phost, EVE_PLL_SOURCE_T pllsource);
EVE_HAL_EXPORT void EVE_Host_pllFreqSelect(EVE_HalContext *phost, EVE_PLL_FREQ_T freq);
#endif

EVE_HAL_EXPORT void EVE_Host_powerModeSwitch(EVE_HalContext *phost, EVE_POWER_MODE_T pwrmode);

#if EVE_SUPPORT_CHIPID_TO(EVE_BT820)
EVE_HAL_EXPORT void EVE_Host_coreReset(EVE_HalContext *phost);

/* This API can only be called when PLL is stopped(SLEEP mode).
For compatibility, set frequency to the EVE_GPU_12MHZ option in the EVE_SETPLLSP1_T table. */
#endif
EVE_HAL_EXPORT void EVE_Host_selectSysClk(EVE_HalContext *phost, EVE_81X_PLL_FREQ_T freq);


#if EVE_SUPPORT_CHIPID_FROM(EVE_BT820)
EVE_HAL_EXPORT void EVE_Host_setPllSp1(EVE_HalContext *phost, EVE_CMD_SYS_PLL_FREQ val);
EVE_HAL_EXPORT void EVE_Host_setClkDiv(EVE_HalContext *phost, EVE_CMD_SYS_CLK_DIV val);
EVE_HAL_EXPORT void EVE_Host_setBootCfg(EVE_HalContext *phost, EVE_CMD_BOOT_CFG val);
EVE_HAL_EXPORT void EVE_Host_bootCfgEn(EVE_HalContext *phost, EVE_CMD_BOOT_CFG_EN val);
EVE_HAL_EXPORT void EVE_Host_setDdrType(EVE_HalContext *phost, EVE_CMD_DDR_TYPE val);
EVE_HAL_EXPORT void EVE_Host_setGpReg(EVE_HalContext *phost, EVE_CMD_GPREG val);
#endif

/**********
** DEBUG **
**********/

/* Display a fullscreen debug message using TEXT8X8.
Uses the back of RAM_G. */
EVE_HAL_EXPORT void EVE_Hal_displayMessage(EVE_HalContext *phost, const char *str, uint16_t size);

/* Display a fullscreen debug message using TEXT8X8.
Uses the back of RAM_G. */
#define EVE_Hal_displayMessageZ(phost, str) EVE_Hal_displayMessage((phost), (str), (uint16_t)strlen((str)))

/*********
** MISC **
*********/

EVE_HAL_EXPORT uint32_t EVE_millis();
EVE_HAL_EXPORT uint64_t EVE_millis64();
EVE_HAL_EXPORT void EVE_sleep(uint32_t ms);

#endif /* #ifndef EVE_HAL_DEFS__H */

/* end of file */
