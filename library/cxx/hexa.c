// Include only basic language features
#ifdef __cplusplus
	#define _Static_assert(value, error) static_assert(value, error)
#else
	#define nullptr NULL
	#ifndef _Static_assert
		#define _Static_assert(value, error)
	#endif
	#ifndef true
		// TODO include std bool when possible
		#define true 1
		#define false 0
		typedef unsigned char bool;
	#endif
#endif

#ifdef __BYTE_ORDER__
	#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
		// Ok
	#else
		#error "Unsupported endianness"
	#endif
#else
	#if defined(__BIG_ENDIAN__) || defined(_BIG_ENDIAN)
		#error "Unsupported endianness"
	#endif
#endif

#if defined(CHAR_BIT) && (CHAR_BIT != 8)
	#error "Unsupported char size"
#endif
#if defined(__CHAR_BIT__) && (__CHAR_BIT__ != 8)
	#error "Unsupported char size"
#endif

#ifndef HEXA_NO_DEFAULT_INCLUDES
	#ifdef __cplusplus
		// #include <new> // Placement new
		// TODO include if C++11:
		// #include <functional> // For [&]
			#endif
		// NOTE `restrict` is #defined AFTER the system includes below — a
		// `#define restrict __restrict` before them rewrites the token inside
		// MSVC's `__declspec(restrict)` (C2485 in corecrt_malloc.h)
	#else
		// TODO include if C11:
		#include <stdbool.h>
	#endif

	#include <stdint.h>
	#include <stdarg.h>
	#include <stddef.h>

	#ifndef HEXA_NO_PLATFORM_INCLUDES
		// TODO don't include any at all,
		// just let module bindings import them
	#include <stdio.h> // printf
	#include <stdlib.h> // malloc
	#include <string.h> // memcpy, memset, memcmp
	#include <wchar.h> // wcslen
	#include <math.h> // NAN, INFINITY, isfinite

	// FFI pivot: the generated TU compiles standalone (own TU, no SDK headers).
	// The only Windows ABI facts it needs are declared here (pointer-sized
	// handle typedefs + the heap/console runtime imports used by HEXA_NEW /
	// HEXA_FREE / HEXA_UNREACHABLE). Everything else binds via @dllImport
	// declares whose prototypes genC emits (suffixed names aliased at link).
	#ifdef _WIN32
		typedef void* HANDLE;
		typedef void* HMODULE;
		typedef void* HLOCAL;
		typedef void* LPSECURITY_ATTRIBUTES;
		typedef void* LPOVERLAPPED;
		typedef void* LPFILETIME;
		typedef void* LPTIME_ZONE_INFORMATION;
		typedef void* HINTERNET;
		typedef void* HWND;
		typedef void* HINSTANCE;
		typedef void* HICON;
		typedef void* HCURSOR;
		typedef void* HMENU;
		typedef void* HBRUSH;
		typedef void* HDC;
		typedef long long (*WNDPROC)(void*, unsigned int, unsigned long long, long long);
		typedef unsigned long* LPDWORD;
		typedef unsigned long u_long;
		#define HEAP_ZERO_MEMORY 0x00000008
		// C linkage: kernel32 exports are undecorated; the references must be
		// too (same reason the dllimport Win32 prototypes alias undecorated).
		#ifdef __cplusplus
		extern "C" {
		#endif
		void* GetProcessHeap(void);
		void* HeapAlloc(void* heap, unsigned long flags, unsigned long long size);
		int HeapFree(void* heap, unsigned long flags, void* ptr);
		void* GetStdHandle(unsigned long id);
		int WriteFile(void* h, const void* buf, unsigned long n, unsigned long* written, void* over);
		int FlushFileBuffers(void* h);
		void ExitProcess(unsigned code);
		#ifdef __cplusplus
		}
		#endif
	#endif

	// FFI pivot: the generated TU is compiled standalone (own TU, own
	// prototypes) — no SDK headers here by design (lean-Windows block
	// removed); module bindings carry what they need via their own
	// @customHeader holders.
	#endif
#endif

// After the system includes: a `restrict` keyword mapping for user code
// (defined earlier it would corrupt `__declspec(restrict)` in MSVC headers)
#ifdef __cplusplus
	#ifndef restrict
		#ifdef __GNUC__
			#define restrict __restrict__
		#else
			#if defined(_MSC_VER) || defined(__clang__)
				#define restrict __restrict
			#else
				#define restrict
			#endif
		#endif
	#endif
#endif

#define true_ (uint8_t)1
#define false_ (uint8_t)0

//#define variadicArgumentsInit() va_list va_lst; va_start(va_lst, c);

#ifndef HEXA_MAIN
	#define HEXA_MAIN main
#endif

#ifdef __cplusplus
	extern "C"
#endif
int HEXA_MAIN(int, char **);


// Small-runtime-helper inlining. The Hexa TU is compiled `/Od` (see
// `build_msvc_hexa.bat`), where plain `inline` means nothing and every helper
// below is a real call: the ARC scope guards (22k sites), the `Any` shape/tag
// predicates (8k sites) and the string builder primitives. `__forceinline` is
// the only form MSVC honours without optimization, so the per-`rc_` cost stays
// a pair of instructions even in a debug build.
#ifndef HEXA_FORCEINLINE
	#ifdef _MSC_VER
		#define HEXA_FORCEINLINE __forceinline
	#else
		#define HEXA_FORCEINLINE inline __attribute__((always_inline))
	#endif
#endif

#ifndef HEXA_NEW
	#ifndef HEXA_NO_PLATFORM_INCLUDES
		#ifdef _WIN32
			// TODO cache GetProcessHeap !
			// TODO should be part of hexa runtime
			#define HEXA_NEW(z) HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, z)
			#define HEXA_UNREACHABLE_PRESENT 1
			static void HEXA_UNREACHABLE(uint32_t where);
			//	unsigned long $_;
			//	HANDLE _ = GetStdHandle((DWORD)(uint32_t)(-11));
			//	WriteFile(_, "UNREACHABLE", 11, &$_, nullptr);
			//	FlushFileBuffers(_);
			//	ExitProcess(where);
			//}
			// NOTE the definition lives in `library/c/hexa.c` (inside its own
			// `extern "C"`) — a plain `static` forward declaration here would
			// contradict that linkage (C2732), and all call sites come after
			// the Defaults section anyway
		#else
			#define HEXA_NEW(z) malloc(z)
			#define HEXA_UNREACHABLE(where) {}
			// TODO ^
		#endif
struct HexaHeader_ { const void* _; int32_t rc_; };

#define HEXA_PAD ((size_t)16)
#define HEXA_CHUNK_ALIGN ((size_t)8)
#define HEXA_POOL_MAX ((size_t)1024)
#define HEXA_CHUNKS_PER_BLOCK ((size_t)256)
#define HEXA_RECLAIM_MIN ((size_t)256)
#define HEXA_GROUP_COUNT ((HEXA_POOL_MAX / HEXA_CHUNK_ALIGN) + (size_t)2)

struct HexaGroup_ {
	struct HexaPad_* inUse_;    // newest at the head (push-on-birth)
	struct HexaPad_* unused_;   // reclaimed chunks, popped by the next birth
	void* bump_;                // next uncarved chunk inside the current block
	size_t left_;               // chunks left in that block
	size_t live_;               // chunks on `inUse_`
	size_t peak_;
	size_t reused_;             // births served from `unused_` (census)
	size_t born_;               // births in this class (monotonic)
	size_t scanAt_;             // next scan is allowed at this `born_` value
	struct HexaPad_* prev_;     // scan cursor: predecessor of `cur_`
	struct HexaPad_* cur_;      // scan cursor: first unvisited chunk
	void* headAt_;              // `inUse_` when the last exhaustive scan ended
	uint8_t done_;              // that scan reached the tail
};
static struct HexaGroup_ hexaGroups_[HEXA_GROUP_COUNT];
static size_t hexaLiveNum_ = 0;
static size_t hexaGroupReclaims_ = 0;
static uint8_t hexaSweeping_ = (uint8_t)0;
static int hexaSweepMode_ = -1;
static uint8_t hexaSweepVerbose_ = (uint8_t)0;

static void hexaSweepLatch_(void) {
	if (hexaSweepMode_ >= 0) return;
	hexaSweepMode_ = 0;
	const char* e_ = getenv("HEXA_SWEEP_MODE");
	if (e_ != nullptr) hexaSweepMode_ = atoi(e_);
	hexaSweepVerbose_ = (getenv("HEXA_SWEEP_VERBOSE") != nullptr) ? (uint8_t)1 : (uint8_t)0;
}

static int8_t hexaSiteOn_ = (int8_t)-1;
#ifdef _WIN32
// C linkage: kernel32 exports are undecorated (same rule as the heap imports).
#ifdef __cplusplus
extern "C" {
#endif
__declspec(dllimport) unsigned short RtlCaptureStackBackTrace(unsigned long skip, unsigned long frames, void** out, unsigned long* hash);
#ifdef __cplusplus
}
#endif
#endif
static void* hexaSiteOf_(void) {
#ifdef _WIN32
	void* f_[4];
	unsigned long h_ = 0;
	unsigned short n_ = RtlCaptureStackBackTrace(2, 4, f_, &h_);
	if (n_ >= (unsigned short)2 && f_[1] != nullptr) return f_[1];
	if (n_ >= (unsigned short)1) return f_[0];
	return nullptr;
#else
	return HEXA_RET_ADDR();
#endif
}
static uint8_t hexaSiteLatch_(void) {
	if (hexaSiteOn_ < 0) hexaSiteOn_ = (getenv("HEXA_SITE_HIST") != nullptr || getenv("HEXA_HOLDERS") != nullptr) ? 1 : 0;
	return (uint8_t)hexaSiteOn_;
}

#ifdef __cplusplus
extern "C" {
#endif
static void hexaSweep(void);
static size_t hexaSweepGroup_(struct HexaGroup_* g_, uint8_t stats_);
#ifdef __cplusplus
}
#endif

#ifndef HEXA_NO_PLATFORM_INCLUDES
	#ifdef _WIN32
		#define HEXA_UNREACHABLE_PRESENT 1
	#else
		#define HEXA_NEW(z) malloc(z)
		#define HEXA_UNREACHABLE_PRESENT 0
		#define HEXA_UNREACHABLE(where) {}
		// TODO ^
	#endif
#else
	#define HEXA_UNREACHABLE_PRESENT 0
	#define HEXA_UNREACHABLE(where) {}
#endif

static void* hexaPlatformRawAlloc(size_t z) {
	#ifdef _WIN32
		// TODO cache GetProcessHeap !
		return HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, (unsigned long long)z);
	#else
		void* p_ = malloc(z);
		if (p_ != nullptr) memset(p_, 0, z);
		return p_;
	#endif
}

static void hexaPlatformRawFree(void* p_) {
	if (p_ == nullptr) return;
	#ifdef _WIN32
		HeapFree(GetProcessHeap(), 0, p_);
	#else
		free(p_);
	#endif
}

static void* hexaChunkBase_(struct HexaPad_* d_) { return (void*)((char*)d_ + HEXA_PAD - d_->size_); }

#define HEXA_CHUNK_OF(z) ((((size_t)(z) + HEXA_PAD) + (HEXA_CHUNK_ALIGN - (size_t)1)) / HEXA_CHUNK_ALIGN * HEXA_CHUNK_ALIGN)
#define HEXA_GROUP_OF(z) (((HEXA_CHUNK_OF(z)) <= HEXA_POOL_MAX) ? ((HEXA_CHUNK_OF(z)) / HEXA_CHUNK_ALIGN) : (HEXA_GROUP_COUNT - (size_t)1))

static size_t hexaGroupChunk_(size_t g_) { return g_ * HEXA_CHUNK_ALIGN; }
static uint8_t hexaGroupPools_(size_t g_) { return (uint8_t)(g_ < HEXA_GROUP_COUNT - (size_t)1); }

static void* hexaChunkBaseIn_(struct HexaPad_* d_, size_t g_) {
	if (hexaGroupPools_(g_) != (uint8_t)0) return (void*)((char*)d_ + HEXA_PAD - hexaGroupChunk_(g_));
	return (void*)((char*)d_ + HEXA_PAD - d_->size_);
}

static void* hexaRawNewAt(size_t z, int line);
static void* hexaCountedNewAt(size_t gidx_, size_t z, int line);
#define HEXA_RAW_NEW(z) hexaRawNewAt((size_t)(z), __LINE__)
#define HEXA_NEW(z)     hexaCountedNewAt(HEXA_GROUP_OF(z), (size_t)(z), __LINE__)

#ifdef __cplusplus
extern "C"
#endif
size_t (*hexaSymName_)(char* out, size_t cap, void* addr) = nullptr;
#if defined(_MSC_VER)
	#include <intrin.h>
	#define HEXA_RET_ADDR() (_ReturnAddress())
#else
	#define HEXA_RET_ADDR() ((void*)0)
#endif

typedef void (*HexaEdgeFn_)(void* child);
static void* hexaHoldTgt_[8];
static struct HexaPad_* hexaHoldPad_[8];
static size_t hexaHoldTgtN_ = 0;
static const void* hexaHolderCurTag_ = nullptr;
static void* hexaHolderCurSite_ = nullptr;
static void* hexaHolderCurObj_ = nullptr;
static const void* hexaHolderTag_[512];
static void* hexaHolderSite_[512];
static size_t hexaHolderNum_[512];
static void* hexaHolderObj_[512];
static void* hexaHoldHit_[8];
static void hexaHolderNote_(const void* tag, void* site) {
	size_t h = (((size_t)tag >> 4) ^ ((size_t)site >> 3)) & (size_t)511;
	size_t guard = (size_t)0;
	while (hexaHolderNum_[h] != (size_t)0 && (hexaHolderTag_[h] != tag || hexaHolderSite_[h] != site)) { h = (h + 1) & (size_t)511; if (++guard >= (size_t)512) return; }
	if (hexaHolderNum_[h] == (size_t)0) hexaHolderObj_[h] = hexaHolderCurObj_;
	hexaHolderTag_[h] = tag;
	hexaHolderSite_[h] = site;
	hexaHolderNum_[h]++;
}
static void hexaHolderEdge_(void* child) {
	if (child == nullptr) return;
	for (size_t i = (size_t)0; i < hexaHoldTgtN_; i++) {
		if (hexaHoldTgt_[i] != child) continue;
		hexaHolderNote_(hexaHolderCurTag_, hexaHolderCurSite_);
		hexaHoldHit_[i] = hexaHolderCurObj_;
		return;
	}
}
static void* hexaFindTarget_ = nullptr;
static void* hexaFoundObj_ = nullptr;
static void hexaFindEdge_(void* child) {
	if (hexaFoundObj_ != nullptr || hexaFindTarget_ == nullptr) return;
	if (child == hexaFindTarget_) hexaFoundObj_ = hexaHolderCurObj_;
}
static void* hexaFindHolder_(void* target, void (*visitEdges)(void*, const void*, HexaEdgeFn_)) {
	hexaFindTarget_ = target;
	hexaFoundObj_ = nullptr;
	for (size_t gi = (size_t)0; gi < HEXA_GROUP_COUNT && hexaFoundObj_ == nullptr; gi++) {
		for (struct HexaPad_* d = hexaGroups_[gi].inUse_; d != nullptr && hexaFoundObj_ == nullptr; d = d->next_) {
			void* hp = hexaChunkBaseIn_(d, gi);
			if (hp == target) continue;
			const void* htag = ((const void**)hp)[0];
			if (htag == nullptr) continue;
			hexaHolderCurObj_ = hp;
			hexaHolderCurTag_ = htag;
			hexaHolderCurSite_ = (hexaGroupPools_(gi) != (uint8_t)0) ? (void*)d->size_ : nullptr;
			visitEdges(hp, htag, hexaFindEdge_);
		}
	}
	return hexaFoundObj_;
}
static void* hexaPadSiteOf_(void* obj) {
	for (size_t gi = (size_t)0; gi < HEXA_GROUP_COUNT; gi++) {
		uint8_t pools_ = hexaGroupPools_(gi);
		for (struct HexaPad_* d = hexaGroups_[gi].inUse_; d != nullptr; d = d->next_) {
			if (hexaChunkBaseIn_(d, gi) != obj) continue;
			return (pools_ != (uint8_t)0) ? (void*)d->size_ : nullptr;
		}
	}
	return nullptr;
}
static void hexaHolderScanImpl_(const char* (*tagName)(const void*), void (*visitEdges)(void*, const void*, HexaEdgeFn_), void (*describe)(void*, const void*, char*, size_t)) {
	static uint8_t on_ = (uint8_t)0;
	if (on_ == (uint8_t)0) { on_ = (getenv("HEXA_HOLDERS") != nullptr) ? (uint8_t)2 : (uint8_t)1; }
	if (on_ != (uint8_t)2) return;
	const char* watch_ = getenv("HEXA_HOLDERS");
	if (watch_ == nullptr || watch_[0] == 0) return;
	// Optional length filter (`HEXA_HOLDERS_LEN=<n>`): the watched class is often
	// an ARRAY, and a length identifies the exact literal (`len=8` = the tops
	// model array, `len=130` = the recents submenu, `len=21` = the File menu).
	const char* lenWant_ = getenv("HEXA_HOLDERS_LEN");
	char lenPat_[48];
	lenPat_[0] = 0;
	if (lenWant_ != nullptr && lenWant_[0] != 0) snprintf(lenPat_, sizeof(lenPat_), "len=%s ", lenWant_);
	size_t total_ = (size_t)0;
	for (size_t gi = (size_t)0; gi < HEXA_GROUP_COUNT; gi++) {
		for (struct HexaPad_* d = hexaGroups_[gi].inUse_; d != nullptr; d = d->next_) {
			const void* tag = ((const void**)hexaChunkBaseIn_(d, gi))[0];
			if (tag == nullptr) continue;
			const char* nm = tagName(tag);
			if (nm == nullptr || strstr(nm, watch_) == nullptr) continue;
			if (lenPat_[0] != 0) {
				char dsc_[160];
				dsc_[0] = 0;
				if (describe != nullptr) describe(hexaChunkBaseIn_(d, gi), tag, dsc_, sizeof(dsc_));
				if (strncmp(dsc_, lenPat_, strlen(lenPat_)) != 0) continue;
			}
			total_++;
		}
	}
	hexaHoldTgtN_ = 0;
	for (size_t i = (size_t)0; i < (size_t)8; i++) hexaHoldHit_[i] = nullptr;
	FILE* f = fopen("live-holders.log", "a");
	if (f == nullptr) return;
	fprintf(f, "live-holders watch=%s total=%llu live=%llu\n", watch_, (unsigned long long)total_, (unsigned long long)hexaLiveNum_);
	if (total_ == (size_t)0) { fclose(f); return; }
	size_t stride_ = total_ / (size_t)8;
	if (stride_ == (size_t)0) stride_ = (size_t)1;
	size_t seen_ = (size_t)0;
	for (size_t gi = (size_t)0; gi < HEXA_GROUP_COUNT && hexaHoldTgtN_ < (size_t)8; gi++) {
		for (struct HexaPad_* d = hexaGroups_[gi].inUse_; d != nullptr && hexaHoldTgtN_ < (size_t)8; d = d->next_) {
			void* p = hexaChunkBaseIn_(d, gi);
			const void* tag = ((const void**)p)[0];
			if (tag == nullptr) continue;
			const char* nm = tagName(tag);
			if (nm == nullptr || strstr(nm, watch_) == nullptr) continue;
			if (lenPat_[0] != 0) {
				char dsc2_[160];
				dsc2_[0] = 0;
				if (describe != nullptr) describe(p, tag, dsc2_, sizeof(dsc2_));
				if (strncmp(dsc2_, lenPat_, strlen(lenPat_)) != 0) continue;
			}
			if ((seen_ % stride_) == (size_t)0) { hexaHoldPad_[hexaHoldTgtN_] = d; hexaHoldTgt_[hexaHoldTgtN_] = p; hexaHoldTgtN_++; }
			seen_++;
		}
	}
	for (size_t i = (size_t)0; i < hexaHoldTgtN_; i++) {
		void* p = hexaHoldTgt_[i];
		const void* tag = ((const void**)p)[0];
		const char* nm = (tag != nullptr) ? tagName(tag) : nullptr;
		// The sample's OWN birth site names the builder the retained shape came
		// from; the holder lines below name who kept it. `rc > 1` means the
		// holders below are not the only owners — read both together.
		void* ssite = (hexaHoldPad_[i] != nullptr) ? (void*)hexaHoldPad_[i]->size_ : nullptr;
		char desc_[160];
		desc_[0] = 0;
		if (describe != nullptr) describe(p, tag, desc_, sizeof(desc_));
		fprintf(f, "  sample %llu %s rc=%d%s%s site=%s\n", (unsigned long long)i, (nm != nullptr ? nm : "(null)"), (int)((struct HexaHeader_*)p)->rc_, (desc_[0] != 0 ? " " : ""), desc_, hexaSiteName_(ssite));
	}
	for (int i = 0; i < 512; i++) { hexaHolderTag_[i] = nullptr; hexaHolderSite_[i] = nullptr; hexaHolderNum_[i] = (size_t)0; }
	for (size_t gi = (size_t)0; gi < HEXA_GROUP_COUNT; gi++) {
		uint8_t pools_ = hexaGroupPools_(gi);
		for (struct HexaPad_* d = hexaGroups_[gi].inUse_; d != nullptr; d = d->next_) {
			void* hp = hexaChunkBaseIn_(d, gi);
			const void* htag = ((const void**)hp)[0];
			if (htag == nullptr) continue;
			hexaHolderCurObj_ = hp;
			hexaHolderCurTag_ = htag;
			hexaHolderCurSite_ = (pools_ != (uint8_t)0) ? (void*)d->size_ : nullptr;
			visitEdges(hp, htag, hexaHolderEdge_);
		}
	}
	size_t done[16];
	for (int k = 0; k < 16; k++) done[k] = (size_t)512;
	for (int rank = 0; rank < 16; rank++) {
		size_t best = (size_t)0;
		size_t bestIdx = (size_t)512;
		for (size_t i = (size_t)0; i < (size_t)512; i++) {
			if (hexaHolderNum_[i] == (size_t)0) continue;
			int dup = 0;
			for (int k = 0; k < rank; k++) { if (done[k] == i) { dup = 1; break; } }
			if (dup != 0) continue;
			if (hexaHolderNum_[i] > best) { best = hexaHolderNum_[i]; bestIdx = i; }
		}
		if (bestIdx == (size_t)512) break;
		done[rank] = bestIdx;
		const char* hnm = (hexaHolderTag_[bestIdx] != nullptr) ? tagName(hexaHolderTag_[bestIdx]) : "(null)";
		char hdesc_[160];
		hdesc_[0] = 0;
		if (describe != nullptr && hexaHolderObj_[bestIdx] != nullptr) describe(hexaHolderObj_[bestIdx], hexaHolderTag_[bestIdx], hdesc_, sizeof(hdesc_));
		fprintf(f, "  holder %d %s edges=%llu%s%s site=%s\n", rank + 1, (hnm != nullptr ? hnm : "(null)"), (unsigned long long)hexaHolderNum_[bestIdx], (hdesc_[0] != 0 ? " " : ""), hdesc_, hexaSiteName_(hexaHolderSite_[bestIdx]));
	}
	// The chain for ONE sample that HAS a holder: sample → its holder → its
	// holder → … → ROOT. The root line names the object whose birth share was
	// never handed back, which is the emitter site the fix has to belong to.
	for (size_t i = (size_t)0; i < hexaHoldTgtN_; i++) {
		if (hexaHoldHit_[i] == nullptr) continue;
		hexaChainDump_(hexaHoldTgt_[i], tagName, visitEdges, describe, f);
		break;
	}
	fclose(f);
}

// OOM diagnosis: HEXA_NEW call-site tracking (watchdog dumps top 10).
// BSS array indexed by __LINE__ (hexa-native.cpp < 400k lines) — no heap, so
// the tracker can't OOM itself or hide the leak it's measuring (a std hash
// table would allocate). Totals are allocated; frees are no-ops on native
// Phase-1, so totals == live. Dumped by HexaDumpAllocTop() on watchdog.
#ifdef _WIN32
#ifndef HEXA_NO_PLATFORM_INCLUDES
#ifndef HEXA_ALLOC_TRACK_MAX_LINE
#define HEXA_ALLOC_TRACK_MAX_LINE 400000
#endif
static size_t hexaAllocCount_[HEXA_ALLOC_TRACK_MAX_LINE];
static size_t hexaAllocBytes_[HEXA_ALLOC_TRACK_MAX_LINE];
static void* HexaTrackAlloc(size_t z, int line) {
	if (line >= 0 && line < HEXA_ALLOC_TRACK_MAX_LINE) {
		hexaAllocCount_[line]++;
		hexaAllocBytes_[line] += z;
	}
	return hexaPlatformRawAlloc(z);
}
#ifdef __cplusplus
extern "C"
#endif
void HexaDumpAllocTop(const char* path) {
	FILE* f = fopen(path, "w");
	if (!f) return;
	fprintf(f, "%s%c", "# Hexa native alloc top (HEXA_NEW __LINE__ in hexa-native.cpp; totals allocated, no frees on Phase-1 so totals == live)", 10);
	fprintf(f, "%s%c", "# rank line count bytes avg", 10);
	size_t totalCount = 0, totalBytes = 0;
	for (int i = 0; i < HEXA_ALLOC_TRACK_MAX_LINE; i++) { totalCount += hexaAllocCount_[i]; totalBytes += hexaAllocBytes_[i]; }
	fprintf(f, "%s%llu%s%llu%c", "# total count=", (unsigned long long)totalCount, " bytes=", (unsigned long long)totalBytes, 10);
	int reported[10]; for (int k = 0; k < 10; k++) reported[k] = -1;
	for (int rank = 0; rank < 10; rank++) {
		size_t bestBytes = 0; int bestLine = -1;
		for (int i = 0; i < HEXA_ALLOC_TRACK_MAX_LINE; i++) {
			int dup = 0; for (int k = 0; k < rank; k++) if (reported[k] == i) { dup = 1; break; }
			if (dup) continue;
			if (hexaAllocBytes_[i] > bestBytes) { bestBytes = hexaAllocBytes_[i]; bestLine = i; }
		}
		if (bestLine < 0 || bestBytes == 0) break;
		reported[rank] = bestLine;
		size_t c = hexaAllocCount_[bestLine];
		size_t b = hexaAllocBytes_[bestLine];
		size_t avg = c ? b / c : 0;
		fprintf(f, "%d %d %llu %llu %llu%c", rank + 1, bestLine, (unsigned long long)c, (unsigned long long)b, (unsigned long long)avg, 10);
	}
	fclose(f);
}
#endif
#endif
static void* hexaRawNewAt(size_t z, int line) {
	#ifdef HEXA_ALLOC_TRACK
		return HexaTrackAlloc(z, line);
	#else
		(void)line;
		return hexaPlatformRawAlloc(z);
	#endif
}
static struct HexaPad_* hexaPopAvail_(struct HexaGroup_* g_, size_t gidx_, size_t z) {
	struct HexaPad_* d_ = g_->unused_;
	if (d_ == nullptr) return nullptr;
	g_->unused_ = d_->next_;
	memset(hexaChunkBaseIn_(d_, gidx_), 0, z);
	// `reused=` on the census line: proves the recycle lists are serving births.
	g_->reused_++;
	return d_;
}

static struct HexaPad_* hexaCarveChunk_(struct HexaGroup_* g_, size_t gidx_, size_t z, int line) {
	uint8_t pools_ = hexaGroupPools_(gidx_);
	size_t chunk_ = (pools_ != (uint8_t)0) ? hexaGroupChunk_(gidx_) : HEXA_CHUNK_OF(z);
	struct HexaPad_* d_;
	if (pools_ != (uint8_t)0) {
		if (g_->left_ == (size_t)0) {
			void* blk_ = hexaRawNewAt(chunk_ * HEXA_CHUNKS_PER_BLOCK, __LINE__);
			if (blk_ == nullptr) return nullptr;
			g_->bump_ = blk_;
			g_->left_ = HEXA_CHUNKS_PER_BLOCK;
		}
		d_ = (struct HexaPad_*)((char*)g_->bump_ + chunk_ - HEXA_PAD);
		g_->bump_ = (void*)((char*)g_->bump_ + chunk_);
		g_->left_--;
	} else {
		void* base_ = hexaRawNewAt(chunk_, line);
		if (base_ == nullptr) return nullptr;
		d_ = (struct HexaPad_*)((char*)base_ + chunk_ - HEXA_PAD);
	}
	d_->size_ = chunk_;
	return d_;
}

static void* hexaCountedNewAt(size_t gidx_, size_t z, int line) {
	if (z == (size_t)0) z = (size_t)1;
	struct HexaGroup_* g_ = &hexaGroups_[gidx_];
	g_->born_++;
	struct HexaPad_* d_ = hexaPopAvail_(g_, gidx_, z);
	if (d_ == nullptr && hexaSweeping_ == (uint8_t)0 && hexaGroupPools_(gidx_) != (uint8_t)0 && g_->born_ >= g_->scanAt_) {
		hexaSweepLatch_();
		if (hexaSweepMode_ != 4 && hexaSweepMode_ != 5) {
			hexaSweeping_ = (uint8_t)1;
			hexaGroupReclaims_++;
			// `stats_ = 0`: the live-string census belongs to the explicit full
			// pass, which resets it before walking.
			hexaSweepGroup_(g_, (uint8_t)0);
			hexaSweeping_ = (uint8_t)0;
			d_ = hexaPopAvail_(g_, gidx_, z);
		}
		g_->scanAt_ = g_->born_ + ((g_->live_ >> 3) > HEXA_RECLAIM_MIN ? (g_->live_ >> 3) : HEXA_RECLAIM_MIN);
	}
	if (d_ == nullptr) d_ = hexaCarveChunk_(g_, gidx_, z, line);
	if (d_ == nullptr) return nullptr;
	void* base_ = hexaChunkBaseIn_(d_, gidx_);
	if (hexaSiteOn_ < 0) hexaSiteLatch_();
	if (hexaSiteOn_ != 0 && hexaGroupPools_(gidx_) != (uint8_t)0) d_->size_ = (size_t)hexaSiteOf_();
	d_->next_ = g_->inUse_;
	g_->inUse_ = d_;
	g_->live_++;
	if (g_->live_ > g_->peak_) g_->peak_ = g_->live_;
	hexaLiveNum_++;
	((struct HexaHeader_*)base_)->rc_ = (int32_t)1;
	return base_;
}

//#define Array_$Null$int32_t$_ Array_$int32_t$_
//#define Array_$int32_t$_ Array_$int32_t_
//#define Array_$int32_t$_$new_ Array_$int32_t_$new_
//#define Map_$int32_t$$int32_t_$new_ Map_$int32_t$int32_t_$new_

// TODO malloc must be at #ifdef _WIN32 or NOT USED AT ALL, but use HEXA_NEW in code gen
#ifdef _WIN32
	//#define malloc(z) HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, z)
#endif
//#define (z) wprintf(L"trace: <%s>\n", z)
#define HEXA_TRACE(z) wprintf(L"Trace: %s\n    at %hs:%d\n", z, __func__, __LINE__)

#ifndef HEXA_FREE
	#ifdef _WIN32
		#define HEXA_FREE(p, z) HeapFree(GetProcessHeap(), 0, p)
	#else
		#define HEXA_FREE(p, z) free(p)
	#endif
#endif

#ifdef __cplusplus
// C++ has no C99 compound literals `(T[]){...}` (C4576) — the generator emits
// `hexaItems<T>(...)` for array/map literals instead. NOTE the buffer leaks
// for now: lifetimes land with the F11 allocator
template <typename T, typename... A>
static inline T* hexaItems(A... a) {
	if constexpr (sizeof...(A) == 0) {
		return (T*)(HEXA_RAW_NEW(sizeof(T)));
	} else {
		T* buffer = (T*)(HEXA_RAW_NEW(sizeof(T) * sizeof...(A)));
		T items[] = {(T)a...};
		for (size_t i = 0; i < sizeof...(A); i++) buffer[i] = items[i];
		return buffer;
	}
}

// F9 true suspension (Phase-1 was pass-through `.value` reads, no suspend).
// Async funs are C++ coroutines returning `Promise<T>*`; `await p` is
// `co_await p` (suspends only when `p` is pending, resumes via the frame
// pump). JS ordering: `initial_suspend=suspend_never` runs sync until the
// first suspending `co_await` (like JS runs sync until the first suspending
// await); `final_suspend=suspend_never` destroys the frame at `co_return`
// (fire-and-forget safe, no leak; the returned `Promise*` heap object leaks
// like every other Phase-1 heap object until F11).
// ARC/F11 note: no ARC guards yet (ArcInserter disconnected), no sweep
// (HEXA_NEW is malloc/HeapAlloc) — nothing can free a suspended frame's
// env, so suspension is use-after-free safe by construction (leaks only).
#include <coroutine>
#include <vector>
// Common prefix of every generated `Promise<T>` struct (vtable first, then the
// ARC header genC injects into EVERY vtable-managed struct, then
// `state/value/reason`). `operator co_await` (emitted per Promise by genC)
// reinterprets to this; no layout change to Hexa structs.
// NOTE `rc_` MUST stay here: it sits between the vtable and `state_` in the
// emitted struct, so without it `await_ready` read `rc_` instead of `state_`
// and `await_resume` returned `state_` (a small int) as an `Any_*` — a
// suspended-forever frame (or a garbage payload) depending on whether
// HEXA_NEW handed out zeroed memory. That was "the app never finishes
// booting": every `await` on a settled promise parked instead of continuing.
struct HexaPromiseBase {
	const void* _;
	int32_t rc_;
	int32_t state_;
	struct Any_* value_;
	struct Any_* reason_;
};
static void hexaThrowAwaitReason_(struct Any_* reason_);
static uint8_t hexaPromiseCatch_(void* promise_);
struct HexaAwaiter {
	void* promise_;
	struct Any_* passthrough_;
	bool await_ready() noexcept {
		if (promise_ == nullptr) return true;
		return ((HexaPromiseBase*)promise_)->state_ != 0;
	}
	void await_suspend(std::coroutine_handle<> h) noexcept;
	struct Any_* await_resume() {
		if (promise_ == nullptr) return passthrough_;
		HexaPromiseBase* pb_ = (HexaPromiseBase*)promise_;
		if (pb_->state_ == 2) hexaThrowAwaitReason_(pb_->reason_);
		return pb_->value_;
	}
};
// Pending `co_await`s: `{promise, handle}` pairs suspended on pending
// promises. Drained by `hexaPumpResumes()` (called from Hexa `timerPump()`
// each frame — the F9 resume driver, zero host edits). Resuming happens
// synchronously on the pump thread (frame-granular, like the `.then` 0ms
// re-arm it replaces); each resume returns to the pump (no deep recursion:
// a resume either suspends again or completes via `final_suspend=never`).
struct HexaPendingAwait { void* promise_; std::coroutine_handle<> handle_; };
static inline std::vector<HexaPendingAwait>& hexaPendingAwaits() {
	static std::vector<HexaPendingAwait> v;
	return v;
}
static inline void HexaAwaiter_await_suspend_impl(void* promise_, std::coroutine_handle<> h) noexcept {
	hexaPendingAwaits().push_back(HexaPendingAwait{promise_, h});
}
inline void HexaAwaiter::await_suspend(std::coroutine_handle<> h) noexcept {
	HexaAwaiter_await_suspend_impl(promise_, h);
}
// Pump: resume every waiter whose promise settled since suspension.
// Swap-remove iteration (order not guaranteed — matches JS microtask
// *eventual* delivery, not exact order; in-tree callers don't depend on
// cross-promise resume order, only on single-promise settle-before-resume).
// `extern "C"` so Hexa `timerPump()` can call it via plain `@rename`
// (unmangled, like the `hexa*` host shims); body is C++ (coroutine_handle).
// Renamed `hexaPumpCoroutines_` when the fiberAwait pump (below, before
// HEXA_PROMISE_CORO) landed: `hexaPumpResumes()` is now the dual-mode entry
// — coroutines only, or coroutines + fiber waiters under HEXA_FIBER_AWAIT.
static inline void hexaPumpCoroutines_() noexcept {
	auto& v = hexaPendingAwaits();
	size_t i = 0;
	while (i < v.size()) {
		void* p = v[i].promise_;
		int32_t settled = 0;
		if (p != nullptr) settled = ((HexaPromiseBase*)p)->state_ != 0;
		else settled = 1;
		if (settled) {
			auto h = v[i].handle_;
			v[i] = v.back();
			v.pop_back();
			if (h) h.resume();
		} else {
			i++;
		}
	}
}
// F9 per-Promise coroutine wiring (invoked by genC `printCoroutines()` as
// `HEXA_PROMISE_CORO(Promise_X_)` inside one inner `extern "C++"` block after
// Types). Single-line macro (no `\` continuations) so `edit_file` never
// double-escapes backslashes; braces are fine in `.c`. `S` is the mangled
// struct (`Promise_$String_`); vtable `S##_$` = `Promise_X__$` (struct `_` +
// `_$`); `HEXA_NEW` zeroes (pending state). `unhandled_exception` exits 3
// (matches crash net; F5 `throw` across coroutines is later work).
// Single `return_value(Any_*)` only (no `return_void` — C3782 forbids both;
// void `co_return;` is emitted as `co_return (Any_*)nullptr` by genC).
// `operator co_await(S&)` takes a class-type reference (C2803 rejects `S*`
// pointer params); genC emits `co_await (*p)` (deref).
static void hexaUnrefPromise_(void* p_);
template <typename S>
struct HexaFinalUnref_ {
	S* promise_;
	bool await_ready() const noexcept { return true; }
	void await_suspend(std::coroutine_handle<>) const noexcept {}
	void await_resume() const noexcept { hexaUnrefPromise_((void*)promise_); }
};
// ── fiberAwait runtime (genC `fiberAwait` define → HEXA_FIBER_AWAIT) ──────
// Stackful same-thread async tasks as an alternative to the C++ coroutines
// above: genC splits every `async fun` into a plain starter (allocates the
// Promise + args record, calls hexaTaskStart_) and a plain impl function
// with a catch trampoline, and lowers `await` to hexaAwait_(). Awaiting a
// settled promise is a state check; awaiting a pending one SwitchToFiber-s
// back to the activation parent (prevTask: whoever started/resumed this
// task), and hexaPumpFibers_ (same timerPump slot) resumes the leaf waiter
// when its promise settles. No thread is ever blocked and a task fiber is
// pinned to its starter thread for life. Unsplit async functions (async
// closures/varargs in the POC) still emit real coroutines and are pumped by
// hexaPumpCoroutines_ above — the dual pump below runs both scans.
// Rules: exceptions never propagate across a SwitchToFiber (the per-fn
// trampoline is the catch boundary; hexaAwait_ rethrows *inside* the
// awaiter fiber); the starter context fiber is the task's prevFiber_ and is
// set once at start — a fiber suspended in a starter call or in hexaAwait_
// can never be completed underneath its children.
#ifdef HEXA_FIBER_AWAIT
#ifdef _WIN32
typedef void (__stdcall* HexaFiberProc_)(void*);
extern "C" {
void* __stdcall CreateFiberEx(unsigned long long, unsigned long long, unsigned long, HexaFiberProc_, void*);
void __stdcall DeleteFiber(void*);
void __stdcall SwitchToFiber(void*);
void* __stdcall ConvertThreadToFiber(void*);
unsigned long long __stdcall GetTickCount64(void);
void timerPump_(void);
}
struct HexaTask_;
struct HexaTask_ {
	void* fiber_;
	HexaPromiseBase* promise_;
	void* record_;
	void (*entry_)(void*);
	// Who to switch back to on suspend/finish. Set ONLY at activation
	// (starter switch-in or pump resume) — never at wake switches. While
	// the task is suspended this may go stale (a fire-and-forget parent can
	// finish and be deleted first; Perfide boot does exactly this) — it is
	// only dereferenced at suspend/finish moments, where the invariant
	// "resumer is blocked waiting for me, or is the main fiber" holds, and
	// re-activation (pump) overwrites it before any dereference.
	HexaTask_* resumerTask_;
	HexaPromiseBase* waitPromise_;
	const char* name_; // emitted fn name (starter passes it; traces only)
	unsigned char done_;
	HexaTask_* next_;
};
// Prefix of every genC-emitted per-function args record (layout contract).
struct HexaTaskBase_ { void* promise_; HexaTask_* task_; };
static __declspec(thread) HexaTask_* hexaCurrentTask_ = nullptr;
static __declspec(thread) void* hexaMainFiber_ = nullptr;
static __declspec(thread) HexaTask_* hexaActiveTasks_ = nullptr;
static __declspec(thread) HexaTask_* hexaTaskPool_ = nullptr;
static __declspec(thread) int hexaThreadInit_ = 0;
// Trace levels (env HEXA_FIBER_TRACE): 1 = slow/error lines only, 2 = full
// start/finish/await trace. File sink ONLY (fiber-trace.log) — stderr spew
// made interactive sessions unusable and slowed the app measurably.
static int hexaFiberTrace_() {
	static int on_ = -1;
	if (on_ < 0) {
		const char* e_ = getenv("HEXA_FIBER_TRACE");
		on_ = (e_ != nullptr && e_[0] == '2') ? 2 : (e_ != nullptr && e_[0] == '1') ? 1 : 0;
	}
	return on_;
}
// Trace sink: stderr AND fiber-trace.log (cwd) — the file copy survives
// detached/headless runs where stderr goes nowhere, and is flushed per line
// so the last lines before a crash always land.
static FILE* hexaFiberTraceFile_() {
	static FILE* f_ = nullptr;
	static int tried_ = 0;
	if (!tried_) {
		tried_ = 1;
		// Truncate per process: append mode accumulated stale full traces
		// across runs and buried the current session's lines.
		f_ = fopen("fiber-trace.log", "w");
	}
	return f_;
}
static unsigned long long hexaFiberNowMs_() {
	return (unsigned long long)GetTickCount64();
}
#define HEXA_FIBER_TRACEF(...) do { if (hexaFiberTrace_() >= 2) { FILE* tf_ = hexaFiberTraceFile_(); if (tf_ != nullptr) { fprintf(tf_, "[fibr %llu] ", hexaFiberNowMs_()); fprintf(tf_, __VA_ARGS__); static int ln_ = 0; if (++ln_ >= 64) { ln_ = 0; fflush(tf_); } } } } while (0)
#define HEXA_FIBER_SLOWF(...) do { if (hexaFiberTrace_() >= 1) { FILE* tf_ = hexaFiberTraceFile_(); if (tf_ != nullptr) { fprintf(tf_, "[fibr %llu] ", hexaFiberNowMs_()); fprintf(tf_, __VA_ARGS__); fflush(tf_); } } } while (0)
static void hexaTaskThreadInit_() {
	if (hexaThreadInit_) return;
	hexaThreadInit_ = 1;
	hexaMainFiber_ = ConvertThreadToFiber(nullptr);
	if (hexaMainFiber_ == nullptr) {
		fprintf(stderr, "hexa fiber: ConvertThreadToFiber failed\n");
		ExitProcess(3);
	}
}
static void hexaDoSwitch_(HexaTask_* t_) {
	HexaTask_* cur_ = hexaCurrentTask_;
	hexaCurrentTask_ = t_;
	unsigned long long t0_ = hexaFiberTrace_() >= 1 ? hexaFiberNowMs_() : 0;
	const char* runName_ = t_ != nullptr ? t_->name_ : nullptr; // capture now: struct may be recycled during the switch
	SwitchToFiber(t_ != nullptr ? t_->fiber_ : hexaMainFiber_);
	if (t0_ != 0) {
		unsigned long long dt_ = hexaFiberNowMs_() - t0_;
		if (dt_ >= (hexaFiberTrace_() >= 2 ? 50u : 100u)) {
			HEXA_FIBER_SLOWF("slow-switch ran=%s task=%p ms=%llu\n", t_ != nullptr ? (runName_ != nullptr ? runName_ : "?") : "<main>", (void*)t_, dt_);
		}
	}
	hexaCurrentTask_ = cur_;
}
// Activation switch-in (starter initial entry, pump resume): records the
// resumer the task must return to on suspend/finish.
static void hexaActivate_(HexaTask_* t_) {
	t_->resumerTask_ = hexaCurrentTask_;
	hexaDoSwitch_(t_);
}
// Wake switch (suspend/finish returning to the resumer): resumer links of
// the woken task are NOT touched — its resumer is still whoever activated it.
static void hexaWake_(HexaTask_* t_) {
	hexaDoSwitch_(t_);
}
static void hexaTaskRecycle_(HexaTask_* t_) {
	t_->fiber_ = nullptr;
	t_->promise_ = nullptr;
	t_->record_ = nullptr;
	t_->entry_ = nullptr;
	t_->resumerTask_ = nullptr;
	t_->waitPromise_ = nullptr;
	t_->name_ = nullptr;
	t_->done_ = 0;
	t_->next_ = hexaTaskPool_;
	hexaTaskPool_ = t_;
}
static HexaTask_* hexaTaskAlloc_() {
	HexaTask_* t_ = hexaTaskPool_;
	if (t_ != nullptr) {
		hexaTaskPool_ = t_->next_;
		return t_;
	}
	return (HexaTask_*)HEXA_NEW(sizeof(HexaTask_));
}
static void hexaTaskUnlink_(HexaTask_* t_) {
	HexaTask_** pp_ = &hexaActiveTasks_;
	while (*pp_ != nullptr) {
		if (*pp_ == t_) {
			*pp_ = t_->next_;
			break;
		}
		pp_ = &(*pp_)->next_;
	}
	t_->next_ = nullptr;
}
static void __stdcall hexaTaskFiberProc_(void* param_) {
	HexaTask_* t_ = (HexaTask_*)param_;
	t_->entry_(t_->record_);
	ExitProcess(3); // unreachable: trampoline ends in hexaTaskFinish_
}
// Start a task eagerly (JS semantics): switch in, run to first suspension
// (await on pending) or completion, switch back, return the promise.
static void* hexaTaskStart_(void* promise_, void (*entry_)(void*), void* record_, const char* name_) {
	hexaTaskThreadInit_();
	HexaTask_* t_ = hexaTaskAlloc_();
	t_->promise_ = (HexaPromiseBase*)promise_;
	t_->record_ = record_;
	t_->entry_ = entry_;
	t_->resumerTask_ = hexaCurrentTask_;
	t_->waitPromise_ = nullptr;
	t_->name_ = name_;
	t_->done_ = 0;
	((HexaTaskBase_*)record_)->promise_ = promise_;
	((HexaTaskBase_*)record_)->task_ = t_;
	t_->fiber_ = CreateFiberEx(1024 * 1024, 64 * 1024, 0, &hexaTaskFiberProc_, t_);
	if (t_->fiber_ == nullptr) {
		fprintf(stderr, "hexa fiber: CreateFiberEx failed\n");
		ExitProcess(3);
	}
	t_->next_ = hexaActiveTasks_;
	hexaActiveTasks_ = t_;
	HEXA_FIBER_TRACEF("start %s task=%p promise=%p prev=%p fiber=%p\n", t_->name_ != nullptr ? t_->name_ : "?", (void*)t_, promise_, (void*)t_->resumerTask_, t_->fiber_);
	hexaActivate_(t_);
	HEXA_FIBER_TRACEF("start-return task=%p done=%d\n", (void*)t_, (int)t_->done_);
	if (t_->done_) {
		DeleteFiber(t_->fiber_);
		hexaTaskRecycle_(t_);
	}
	return promise_;
}
// Trampoline tail (per-fn, genC-emitted): promise settled, args record
// released/freed by the trampoline; here the task's promise frame share is
// dropped and control returns to the activation parent. Never returns.
static void hexaTaskFinish_(HexaTask_* t_) {
	HEXA_FIBER_TRACEF("finish %s task=%p promise=%p state=%d value=%p\n", t_->name_ != nullptr ? t_->name_ : "?", (void*)t_, (void*)t_->promise_, (int)t_->promise_->state_, (void*)t_->promise_->value_);
	t_->done_ = 1;
	hexaTaskUnlink_(t_);
	hexaUnrefPromise_((void*)t_->promise_);
	hexaWake_(t_->resumerTask_);
	ExitProcess(3); // unreachable: resumer deletes this fiber
}
// `await` core (erased Any_* result, like HexaAwaiter::await_resume):
// settled → value / rethrow reason; pending → suspend this task fiber
// until the pump (or the settling task's finish-switch) resumes it.
static __declspec(thread) int hexaAwaitTick_ = 0;
static struct Any_* hexaAwait_(void* promise_) {
	HexaPromiseBase* p_ = (HexaPromiseBase*)promise_;
	for (;;) {
		if (p_->state_ != 0) {
			// Cooperative yield: sync-backed promises (fs.promises and
			// friends) settle instantly, so a tool-heavy async task can run
			// an entire multi-tool turn without ever suspending — the pump
			// (and therefore the host frame loop) never regains the thread
			// and the GUI looks dead. Every 256 settled awaits, register
			// on the (already settled) promise and switch to the resumer;
			// the activation chain unwinds to the main fiber, the pump
			// budget returns to the host loop for a frame, and the pump
			// scan resumes this task on a later iteration.
			HexaTask_* t_ = hexaCurrentTask_;
			if (t_ != nullptr && ++hexaAwaitTick_ >= 256) {
				hexaAwaitTick_ = 0;
				t_->waitPromise_ = p_;
				HEXA_FIBER_TRACEF("await-yield promise=%p task=%p\n", (void*)p_, (void*)t_);
				hexaWake_(t_->resumerTask_);
				t_->waitPromise_ = nullptr;
				continue;
			}
			if (p_->state_ == 1) return p_->value_;
			hexaThrowAwaitReason_(p_->reason_);
			return p_->value_;
		}
		HexaTask_* t_ = hexaCurrentTask_;
		HEXA_FIBER_TRACEF("await-pending %s promise=%p task=%p\n", t_ != nullptr && t_->name_ != nullptr ? t_->name_ : "?", (void*)p_, (void*)t_);
		if (t_ == nullptr) {
			HEXA_FIBER_SLOWF("await-spin-fallback promise=%p (await outside task!)\n", (void*)p_);
			// Await outside an async task (typer forbids it) on a pending
			// promise: spin the frame pump until it settles. POC fallback
			// only — reentrant timerPump iterates the same timer list the
			// outer pump may be walking, so this path must stay cold.
			while (p_->state_ == 0) timerPump_();
			continue;
		}
		t_->waitPromise_ = p_;
		hexaWake_(t_->resumerTask_);
		t_->waitPromise_ = nullptr;
		HEXA_FIBER_TRACEF("await-resumed %s promise=%p task=%p state=%d value=%p\n", t_->name_ != nullptr ? t_->name_ : "?", (void*)p_, (void*)t_, (int)p_->state_, (void*)p_->value_);
	}
}
// Set when the budget below defers settled waiters to a later pump;
// cleared when a pump drains the scan. The host loop polls this to
// park 0 ms while async work is pending (priority: paint first, park
// only when actually idle — see main-hexa.cpp loop).
static int hexaDeferredFlag_ = 0;
static void hexaPumpFibers_() {
	// Bounded activations per pump call: resuming a task can settle the
	// next waiter's promise, whose resume runs more sync tool work, whose
	// settle resumes the next... an unbounded quiescence loop monopolizes
	// the main thread for a whole agent turn (no frames, no messages).
	// Leftover settled waiters resume on the next pump (next host-loop
	// iteration) — the slice bounds preemption latency for paint/input,
	// it does not throttle throughput: the host re-enters the pump
	// immediately while this flag is set (park 0).
	int budget_ = 256;
	unsigned long long pumpT0_ = hexaFiberNowMs_();
	for (;;) {
		HexaTask_* found_ = nullptr;
		for (HexaTask_* t_ = hexaActiveTasks_; t_ != nullptr; t_ = t_->next_) {
			if (t_->waitPromise_ != nullptr && t_->waitPromise_->state_ != 0) {
				found_ = t_;
				break;
			}
		}
		if (found_ == nullptr) {
			hexaDeferredFlag_ = 0;
			return;
		}
		if (--budget_ < 0 || hexaFiberNowMs_() - pumpT0_ > 16) {
			hexaDeferredFlag_ = 1;
			HEXA_FIBER_TRACEF("pump budget exhausted, deferring\n");
			return;
		}
		HEXA_FIBER_TRACEF("pump-resume %s task=%p promise=%p\n", found_->name_ != nullptr ? found_->name_ : "?", (void*)found_, (void*)found_->waitPromise_);
		hexaActivate_(found_);
		if (found_->done_) {
			DeleteFiber(found_->fiber_);
			hexaTaskRecycle_(found_);
		}
	}
}
extern "C" inline void hexaPumpResumes() noexcept {
	hexaPumpCoroutines_();
	hexaPumpFibers_();
}
// Host-loop priority query (via c.hexa `pumpDeferredWork`): 1 while
// budget-deferred settled fiber waiters remain for the next pump.
extern "C" inline int hexaPumpDeferredWork_(void) {
	return hexaDeferredFlag_;
}
#endif // _WIN32
#else // !HEXA_FIBER_AWAIT
extern "C" inline void hexaPumpResumes() noexcept {
	hexaPumpCoroutines_();
}
// Coroutine pump drains every settled waiter per call — nothing defers.
extern "C" inline int hexaPumpDeferredWork_(void) {
	return 0;
}
#endif // HEXA_FIBER_AWAIT
#define HEXA_PROMISE_CORO(S) struct HexaPromiseType_##S { S* promise_; S* get_return_object() noexcept { void** mem = (void**)HEXA_NEW(sizeof(S)); mem[0] = (void*)&S##_$; HexaPromiseBase* pb_ = (HexaPromiseBase*)mem; pb_->rc_ = 2; pb_->state_ = 0; pb_->value_ = nullptr; pb_->reason_ = nullptr; promise_ = (S*)mem; return promise_; } std::suspend_never initial_suspend() noexcept { return {}; } HexaFinalUnref_<S> final_suspend() noexcept { return HexaFinalUnref_<S>{promise_}; } void unhandled_exception() noexcept { if (!hexaPromiseCatch_(promise_)) ExitProcess(3); } void return_value(Any_* v) noexcept { promise_->value_ = v; promise_->state_ = 1; } }; HexaAwaiter operator co_await(S& p) noexcept { return HexaAwaiter{(void*)&p}; } namespace std { template<typename... A> struct coroutine_traits<S*, A...> { using promise_type = HexaPromiseType_##S; }; }
#endif
/*
#ifdef __cplusplus
	serialPrintln(L"<Tofita> __cplusplus");
#else
	serialPrintln(L"<Tofita> !__cplusplus");
#endif
#if defined(__clang__)
	serialPrintln(L"<Tofita> __clang__");
#elif defined(__GNUC__) || defined(__GNUG__)
	serialPrintln(L"<Tofita> __GNUC__");
#elif defined(_MSC_VER)
	serialPrintln(L"<Tofita> _MSC_VER");
#endif
*/

// Deallocation of all resources
#ifndef HEXA_END
	#define HEXA_END hexaEnd();
#endif

// DLL precise (unmangled) linking names
// Note: requires -std=gnu17 in C mode
#define HEXA_LINK(name) asm(name)
#ifndef __GNUC__
    #ifndef __clang__
		// Not supported by MSVC — undef first to avoid C4005 redefinition
		#undef HEXA_LINK
		#define HEXA_LINK(name)
	#endif
#endif

//#define $null ((Any_ *)0)
//#define $bool uint8_t
//#define $true 1        // 0b00000001
//#define $false 0       //          ^
//#define $bool_null 254 // 0b11111110
// Runtime code is under MIT license
// Forward
struct String_;
struct Any_;
struct AnyValue_ {
	struct Any_* value_;
	// Chains `proxy->member(...)` back through `Any_` (never null)
	struct Any_* operator->() const;
	// Used as `Any_*` (casts, implicit params, assignments)
	operator struct Any_*() const { return value_; }
	// Converts to ANY typed slot the code generator expects (pointers and
	// scalars alike) — Phase 1 stub semantics, F10 reflection replaces it
	template <typename T> operator T() const { return T(); }
	// Dynamic call (`fn(...)` on `Any`) — returns another proxy
	template <typename... A> struct AnyValue_ operator()(A... args) const { return AnyValue_{value_}; }
	// Placeholder comparisons/arithmetic so dynamic values survive typed
	// contexts (real semantics per D7 with F10)
	template <typename T> uint8_t operator==(T other) const { return 0; }
	template <typename T> uint8_t operator!=(T other) const { return 1; }
	// Null checks ARE meaningful even in Phase 1 (JS: `x != null` is false
	// exactly when x is null) — and guards like `if (obj.field != null)`
	// must not pass on a null receiver, or the guarded deref AVs. These
	// non-template overloads win over the templates above for nullptr
	// (`decltype(nullptr)` needs no includes).
	uint8_t operator==(decltype(nullptr)) const { return value_ == nullptr; }
	uint8_t operator!=(decltype(nullptr)) const { return value_ != nullptr; }
	// Compound assignment on dynamic members (`obj.field += 1`) — F10
	// turns these into real `set` reflections
	template <typename T> AnyValue_ operator+=(T) const { return *this; }
	template <typename T> AnyValue_ operator-=(T) const { return *this; }
	template <typename T> AnyValue_ operator*=(T) const { return *this; }
	template <typename T> AnyValue_ operator/=(T) const { return *this; }
};

// Arithmetic/comparison with dynamic values — THREE overloads per operator
// (both dynamic / dynamic-left / dynamic-right) so no call is ambiguous
// (Phase 1 stubs — real semantics per D7 with F10)
#define HEXA_ANY_BINOP(op, ret) \
	static inline ret operator op(AnyValue_ a, AnyValue_ b) { return 0; } \
	template <typename T> static inline ret operator op(AnyValue_ a, T b) { return 0; } \
	template <typename T> static inline ret operator op(T a, AnyValue_ b) { return 0; }
HEXA_ANY_BINOP(+, int64_t)
HEXA_ANY_BINOP(-, int64_t)
HEXA_ANY_BINOP(*, int64_t)
HEXA_ANY_BINOP(/, int64_t)
HEXA_ANY_BINOP(%, int64_t)
HEXA_ANY_BINOP(<, uint8_t)
HEXA_ANY_BINOP(>, uint8_t)
HEXA_ANY_BINOP(<=, uint8_t)
HEXA_ANY_BINOP(>=, uint8_t)
#undef HEXA_ANY_BINOP
struct Any_ {
	// Field get (`obj.field`) — the receiver stands in for the result so
	// chains keep a live pointer (Phase 1 no-op)
	struct AnyValue_ let_(struct String_* name_) { return AnyValue_{this}; }
	// Field set (`obj.field = value`)
	void $set(struct String_* name_, struct Any_* value_) { }
	// Dynamic call (`fn(...)` where `fn` is an `Any` value)
	template <typename... A> struct AnyValue_ operator()(A... args) { return AnyValue_{this}; }
};
typedef struct Any_ Any_;
inline Any_* AnyValue_::operator->() const {
	static Any_ stub;
	return (value_ != nullptr)? value_ : &stub;
// ── threadPool skeleton (HEXA_THREAD_POOL): explicit spawn under ops ──────
// Workers execute RAW native ops only (op-descriptor jobs): no Hexa code,
// no Hexa heap, no fibers on worker threads. The owner thread enqueues a
// job, gets back a Promise (slot-cached: a descriptor's promise is reused
// while its rc_ == 1 — only the slot share remains — and freshly allocated
// otherwise), and awaits it like any other promise. Completion is an
// interlocked settle hinge: payload fields are written first, then
// `state_` flips via InterlockedExchange (full barrier). Result bytes are
// malloc'd by the worker; ownership transfers to the owner thread at
// take-result, where Hexa objects are materialized (owner thread only).
// Hexa-side API (library/c/fs.hexa + process.hexa declare):
// hexaPoolReadFileCached_ / hexaPoolWriteFileCached_ /
// hexaPoolReaddirCached_ / hexaPoolStatCached_ / hexaPoolHttpCached_ /
// hexaPoolPipeReadCached_ / hexaPoolPipeWriteCached_ / hexaPoolResultLen_ /
// hexaPoolResultError_ / hexaPoolResultCount_ / hexaPoolEntryLen_ /
// hexaPoolEntryIsDir_ / hexaPoolEntryName_ / hexaPoolStatAttrs_ /
// hexaPoolStatSize_ / hexaPoolStatMtimeMs_ / hexaPoolHttpStatus_ /
// hexaPoolHttpStage_ / hexaPoolHttpHeaders_ / hexaPoolTakeResult_ /
// hexaPoolReleaseJob_ / hexaStringFromUtf8Bytes_ / hexaMemcpyRaw_ /
// hexaFreeRaw_.
// PLACEMENT: this section must stay AFTER the `HexaNone_` definition
// (the settle hinge writes `&HexaNone_`; it is `static`, so do NOT
// forward-declare it — a prior extern/static mismatch cost a linkage
// error). It only needs `HexaPromiseBase` (earlier), `HexaNone_`, and
// the `String_$fromUTF16*` declares below.
#ifdef HEXA_THREAD_POOL
#ifdef _WIN32
#include <atomic>
// String_ is defined further down this prologue; the pool only passes
// pointers around and reads length_/bytes_ through this mirror (layout
// contract, same pattern as HexaPromiseBase).
struct String_;
typedef struct String_ String_;
struct HexaStringMirror_ {
	const void* _;
	int32_t rc_;
	int32_t length_;
	const void* next_;
	int32_t bytesLength_;
	int32_t bytesHash_;
	const uint16_t* bytes_;
};
// Buffer layout mirror (class Buffer in library/c/c.hexa: length, bytes) —
// enqueue copies request/write payloads out of live Hexa Buffers.
struct HexaBufferMirror_ {
	const void* _;
	int32_t rc_;
	int32_t length_;
	const unsigned char* bytes_;
};
extern "C" {
void* __stdcall CreateSemaphoreW(const void*, long, long, const uint16_t*);
int __stdcall ReleaseSemaphore(void*, long, long*);
unsigned long __stdcall WaitForSingleObject(void*, unsigned long);
void* __stdcall CreateThread(void*, size_t, unsigned long (__stdcall*)(void*), void*, unsigned long, unsigned long*);
void __stdcall AcquireSRWLockExclusive(void*);
void __stdcall ReleaseSRWLockExclusive(void*);
unsigned long __stdcall GetLastError(void);
int __stdcall MultiByteToWideChar(unsigned int, unsigned long, const char*, int, uint16_t*, int);
int __stdcall WideCharToMultiByte(unsigned int, unsigned long, const uint16_t*, int, char*, int, const char*, int*);
void* __stdcall CreateFileW(const uint16_t*, unsigned long, unsigned long, const void*, unsigned long, unsigned long, const void*);
int __stdcall ReadFile(void*, void*, unsigned long, unsigned long*, void*);
int __stdcall WriteFile(void*, const void*, unsigned long, unsigned long*, void*);
int __stdcall GetFileSizeEx(void*, long long*);
int __stdcall CloseHandle(void*);
int __stdcall GetProcessAffinityMask(void*, unsigned long long*, unsigned long long*);
int __stdcall GetLogicalProcessorInformationEx(int, void*, unsigned long*);
unsigned long __stdcall GetModuleFileNameW(void*, uint16_t*, unsigned long);
void* __stdcall FindFirstFileW(const uint16_t*, void*);
int __stdcall FindNextFileW(void*, void*);
int __stdcall FindClose(void*);
int __stdcall GetFileAttributesExW(const uint16_t*, int, void*);
// WinHTTP (worker-side single round trip; winhttp.lib via the TU's own
// `#pragma comment(lib)` in library/c/win32.hexa — same surface the Hexa
// httpSingleRequest uses, re-declared pointer-shaped for raw workers).
void* __stdcall WinHttpOpen(const uint16_t*, unsigned long, const uint16_t*, const uint16_t*, unsigned long);
void* __stdcall WinHttpConnect(void*, const uint16_t*, unsigned short, unsigned long);
void* __stdcall WinHttpOpenRequest(void*, const uint16_t*, const uint16_t*, const uint16_t*, const uint16_t*, const uint16_t*, unsigned long);
int __stdcall WinHttpSendRequest(void*, const uint16_t*, unsigned long, unsigned char*, unsigned long, unsigned long, unsigned long long);
int __stdcall WinHttpReceiveResponse(void*, void*);
int __stdcall WinHttpQueryHeaders(void*, unsigned long, const uint16_t*, void*, unsigned long*, void*);
int __stdcall WinHttpQueryDataAvailable(void*, unsigned long*);
int __stdcall WinHttpReadData(void*, void*, unsigned long, unsigned long*);
int __stdcall WinHttpSetOption(void*, unsigned long, void*, unsigned long);
int __stdcall WinHttpSetTimeouts(void*, int, int, int, int);
int __stdcall WinHttpCloseHandle(void*);
// String factories defined in the generated body (library/c/string.hexa):
// fromUTF16Own ADOPTS the malloc'd buffer (length counted, embedded NULs ok).
String_* String_$fromUTF16Own_(uint16_t*, int32_t);
String_* String_$fromUTF16z_(const uint16_t*);
}
// Defined by genC after Types (static, needs complete Promise_$Any_).
// MUST keep C++ linkage: genC emits the definition inside its
// `extern "C++"` region — declaring it inside the extern "C" block
// above is a linkage contradiction MSVC rejects (C2732; clang accepts).
static void* hexaNewPromiseAny_(void);
#define HEXA_POOL_OP_READFILE 1
#define HEXA_POOL_OP_WRITEFILE 2
#define HEXA_POOL_OP_READDIR 3
#define HEXA_POOL_OP_STAT 4
#define HEXA_POOL_OP_HTTP 5
#define HEXA_POOL_OP_PIPE_READ 6
#define HEXA_POOL_OP_PIPE_WRITE 7
struct HexaPoolJob_ {
	HexaPromiseBase* promise_; // slot promise (cached; reused while rc_ == 1)
	uint16_t* path_;           // malloc'd UTF-16 copy (owner frees at release)
	uint16_t* content_;        // WRITEFILE: malloc'd UTF-16 payload copy (owner frees at release)
	int32_t contentLen_;       // WRITEFILE: payload length in UTF-16 units (embedded NULs ok)
	uint32_t statAttrs_;       // STAT: dwFileAttributes (worker-written, owner-read)
	double statSize_;          // STAT: file size as double (FsStatInfo.size is Float)
	double statMtimeMs_;       // STAT: write-time converted to Unix ms (sync-parity)
	void* pipe_;               // PIPE_READ/WRITE: borrowed raw pipe HANDLE (not owned by the job)
	uint16_t* httpMethod_;     // HTTP: malloc'd copies (owner frees at release)
	uint16_t* httpHost_;
	uint16_t* httpPath_;
	uint16_t* httpHeaders_;
	unsigned char* reqBody_;   // HTTP/PIPE_WRITE: malloc'd payload copy (owner frees at release)
	int32_t reqBodyLen_;
	int32_t httpPort_;
	int32_t httpSecure_;
	int32_t timeoutMs_;
	int32_t httpStatus_;       // HTTP result: status code (worker-written)
	int32_t httpStage_;        // HTTP failure stage 1..5 (owner maps to message text; 6 = reading, never an error)
	uint16_t* httpHeadersOut_; // HTTP result: malloc'd raw headers (owner frees at release)
	int32_t httpHeadersLen_;   // byte count of httpHeadersOut_ as returned by WinHTTP
	unsigned char* buf_;       // worker malloc'd result (ownership transfers at take)
	int32_t len_;
	unsigned long err_;        // Win32 error (0 = ok); owner checks before touching buf_
	int32_t op_;
	HexaPoolJob_* next_;       // queue / free-list link
	HexaPoolJob_* allNext_;    // registry link (every live descriptor)
};
static void* hexaPoolLock_ = nullptr; // SRWLOCK_INIT
// Work-queue signal: a SEMAPHORE, not an auto-reset event — back-to-back
// enqueues must not coalesce wakeups (two SetEvents while signaled wake
// only one worker and strand the second job; caught by the concurrent
// pool-readfile test). One ReleaseSemaphore per job; the count also makes
// the workers-starting-after-first-spawn race harmless.
static void* hexaPoolQueueSem_ = nullptr;
static HexaPoolJob_* hexaPoolQueueHead_ = nullptr;
static HexaPoolJob_* hexaPoolQueueTail_ = nullptr;
static HexaPoolJob_* hexaPoolFree_ = nullptr;
static HexaPoolJob_* hexaPoolAll_ = nullptr;
static int hexaPoolInited_ = 0;
static void hexaPoolLockEnter_(void) { AcquireSRWLockExclusive(&hexaPoolLock_); }
static void hexaPoolLockExit_(void) { ReleaseSRWLockExclusive(&hexaPoolLock_); }
static void hexaPoolExecReadFile_(HexaPoolJob_* job_) {
	job_->buf_ = nullptr;
	job_->len_ = 0;
	job_->err_ = 0;
	if (job_->path_ == nullptr) {
		job_->err_ = 87; // ERROR_INVALID_PARAMETER (empty path)
		return;
	}
	void* h_ = CreateFileW(job_->path_, 0x80000000u, 0x00000003u, nullptr, 3u, 0x80u, nullptr);
	if (h_ == (void*)(int64_t)-1) {
		job_->err_ = GetLastError();
		return;
	}
	long long sz_ = 0;
	if (!GetFileSizeEx(h_, &sz_) || sz_ < 0 || sz_ > (512LL << 20)) {
		job_->err_ = GetLastError() != 0 ? GetLastError() : 87;
		CloseHandle(h_);
		return;
	}
	unsigned char* buf_ = (unsigned char*)malloc(sz_ > 0 ? (size_t)sz_ : 1);
	if (buf_ == nullptr) {
		job_->err_ = 14; // ERROR_OUTOFMEMORY
		CloseHandle(h_);
		return;
	}
	unsigned long total_ = 0;
	while ((long long)total_ < sz_) {
		unsigned long want_ = (unsigned long)(((sz_ - (long long)total_) > 65536) ? 65536 : (sz_ - (long long)total_));
		unsigned long done_ = 0;
		if (!ReadFile(h_, buf_ + total_, want_, &done_, nullptr) || done_ == 0) {
			job_->err_ = GetLastError() != 0 ? GetLastError() : 109; // ERROR_BROKEN_PIPE-ish short read
			break;
		}
		total_ += done_;
	}
	CloseHandle(h_);
	if (job_->err_ != 0) {
		free(buf_);
		return;
	}
	job_->buf_ = buf_;
	job_->len_ = (int32_t)total_;
}
// WRITEFILE: the payload arrives as the descriptor's UTF-16 copy (never a
// live Hexa String); the worker converts to UTF-8 into its own malloc'd
// buffer (raw Win32 only), then writes. Mirrors Fs.writeFileSync
// (CREATE_ALWAYS, share read/write, 64 KiB chunks) minus the Hexa heap.
// No result buffer: buf_ stays nullptr, len_ = bytes written.
static void hexaPoolExecWriteFile_(HexaPoolJob_* job_) {
	job_->buf_ = nullptr;
	job_->len_ = 0;
	job_->err_ = 0;
	if (job_->path_ == nullptr) {
		job_->err_ = 87; // ERROR_INVALID_PARAMETER (empty path)
		return;
	}
	void* h_ = CreateFileW(job_->path_, 0x40000000u, 0x00000003u, nullptr, 2u, 0x80u, nullptr);
	if (h_ == (void*)(int64_t)-1) {
		job_->err_ = GetLastError();
		return;
	}
	unsigned char* bytes_ = nullptr;
	int32_t nBytes_ = 0;
	if (job_->content_ != nullptr && job_->contentLen_ > 0) {
		int n_ = WideCharToMultiByte(65001u, 0, job_->content_, job_->contentLen_, nullptr, 0, nullptr, nullptr);
		if (n_ <= 0) {
			job_->err_ = GetLastError() != 0 ? GetLastError() : 13; // ERROR_INVALID_DATA
			CloseHandle(h_);
			return;
		}
		bytes_ = (unsigned char*)malloc((size_t)n_);
		if (bytes_ == nullptr) {
			job_->err_ = 14; // ERROR_OUTOFMEMORY
			CloseHandle(h_);
			return;
		}
		WideCharToMultiByte(65001u, 0, job_->content_, job_->contentLen_, (char*)bytes_, n_, nullptr, nullptr);
		nBytes_ = n_;
	}
	unsigned long total_ = 0;
	while ((int32_t)total_ < nBytes_) {
		unsigned long want_ = (unsigned long)(((nBytes_ - (int32_t)total_) > 65536) ? 65536 : (nBytes_ - (int32_t)total_));
		unsigned long done_ = 0;
		if (!WriteFile(h_, bytes_ + total_, want_, &done_, nullptr) || done_ == 0) {
			job_->err_ = GetLastError() != 0 ? GetLastError() : 109; // ERROR_BROKEN_PIPE-ish short write
			break;
		}
		total_ += done_;
	}
	CloseHandle(h_);
	free(bytes_);
	job_->len_ = (int32_t)total_;
}
// READDIR: worker walks FindFirstFileW/FindNextFileW over `<path>\*` and
// packs every entry into one malloc'd buffer —
//   int32 count, then per entry: int32 nameLen (UTF-16 units),
//   int32 isDir, uint16 name[] (no NUL). "." / ".." skipped (Node parity
//   with Fs.readdirSync). Owner materializes Strings/FsDirentInfo from
//   the buffer via the entry accessors below; take-result ownership
//   applies to buf_ as with READFILE (here: freed at release, the
//   materialized Strings own their copies).
static void hexaPoolExecReaddir_(HexaPoolJob_* job_) {
	job_->buf_ = nullptr;
	job_->len_ = 0;
	job_->err_ = 0;
	if (job_->path_ == nullptr) {
		job_->err_ = 87; // ERROR_INVALID_PARAMETER (empty path)
		return;
	}
	size_t plen_ = 0;
	while (job_->path_[plen_] != 0) plen_++;
	uint16_t* pat_ = (uint16_t*)malloc((plen_ + 3) * sizeof(uint16_t));
	if (pat_ == nullptr) {
		job_->err_ = 14; // ERROR_OUTOFMEMORY
		return;
	}
	memcpy(pat_, job_->path_, plen_ * sizeof(uint16_t));
	pat_[plen_] = (uint16_t)'\\';
	pat_[plen_ + 1] = (uint16_t)'*';
	pat_[plen_ + 2] = 0;
	unsigned char data_[592];
	memset(data_, 0, sizeof(data_));
	void* h_ = FindFirstFileW(pat_, data_);
	free(pat_);
	if (h_ == (void*)(int64_t)-1) {
		job_->err_ = GetLastError();
		return;
	}
	size_t cap_ = 4096;
	size_t used_ = 4; // header (count) reserved, patched at the end
	int32_t count_ = 0;
	unsigned char* buf_ = (unsigned char*)malloc(cap_);
	if (buf_ == nullptr) {
		FindClose(h_);
		job_->err_ = 14;
		return;
	}
	for (;;) {
		uint32_t attrs_ = *(uint32_t*)(data_);
		uint16_t* nameW_ = (uint16_t*)(data_ + 44);
		size_t nlen_ = 0;
		while (nlen_ < 260 && nameW_[nlen_] != 0) nlen_++;
		int isDot_ = (nlen_ == 1 && nameW_[0] == (uint16_t)'.') || (nlen_ == 2 && nameW_[0] == (uint16_t)'.' && nameW_[1] == (uint16_t)'.');
		if (!isDot_) {
			size_t need_ = used_ + 8 + nlen_ * sizeof(uint16_t);
			if (need_ > cap_) {
				size_t ncap_ = cap_ * 2;
				while (ncap_ < need_) ncap_ *= 2;
				unsigned char* nbuf_ = (unsigned char*)realloc(buf_, ncap_);
				if (nbuf_ == nullptr) {
					free(buf_);
					FindClose(h_);
					job_->err_ = 14;
					return;
				}
				buf_ = nbuf_;
				cap_ = ncap_;
			}
			*(int32_t*)(buf_ + used_) = (int32_t)nlen_;
			*(int32_t*)(buf_ + used_ + 4) = (attrs_ & 0x10u) != 0 ? 1 : 0; // FILE_ATTRIBUTE_DIRECTORY
			memcpy(buf_ + used_ + 8, nameW_, nlen_ * sizeof(uint16_t));
			used_ = need_;
			count_++;
		}
		if (!FindNextFileW(h_, data_)) break;
	}
	FindClose(h_);
	*(int32_t*)buf_ = count_;
	job_->buf_ = buf_;
	job_->len_ = (int32_t)used_;
}
// STAT: worker fills the stat fields from GetFileAttributesExW
// (WIN32_FILE_ATTRIBUTE_DATA: attrs@0, writeTime@20, sizeHigh@28,
// sizeLow@32). mtimeMs conversion mirrors Fs.statInfoSync exactly
// (only meaningful for files; the owner wrapper leaves dirs at 0).
static void hexaPoolExecStat_(HexaPoolJob_* job_) {
	job_->buf_ = nullptr;
	job_->len_ = 0;
	job_->err_ = 0;
	job_->statAttrs_ = 0;
	job_->statSize_ = 0;
	job_->statMtimeMs_ = 0;
	if (job_->path_ == nullptr) {
		job_->err_ = 87; // ERROR_INVALID_PARAMETER (empty path)
		return;
	}
	unsigned char data_[36];
	memset(data_, 0, sizeof(data_));
	if (!GetFileAttributesExW(job_->path_, 0, data_)) {
		job_->err_ = GetLastError();
		return;
	}
	job_->statAttrs_ = *(uint32_t*)(data_);
	uint64_t ticks_ = *(uint64_t*)(data_ + 20);
	if (ticks_ >= 116444736000000000ULL) job_->statMtimeMs_ = (double)(ticks_ - 116444736000000000ULL) / 10000.0;
	job_->statSize_ = (double)(*(uint32_t*)(data_ + 28)) * 4294967296.0 + (double)(*(uint32_t*)(data_ + 32));
}
// PIPE_READ: one blocking ReadFile of up to 64 KiB from a child pipe.
// len_==0 (or err_!=0) is EOF/error — the owner reader loop stops.
// The handle is borrowed: the owner must not close it while a read job
// is in flight (finish/kill closes only after process exit, which
// itself delivers the EOF this read is waiting for).
static void hexaPoolExecPipeRead_(HexaPoolJob_* job_) {
	job_->buf_ = nullptr;
	job_->len_ = 0;
	job_->err_ = 0;
	if (job_->pipe_ == nullptr) {
		job_->err_ = 87;
		return;
	}
	unsigned char* buf_ = (unsigned char*)malloc(65536);
	if (buf_ == nullptr) {
		job_->err_ = 14;
		return;
	}
	unsigned long got_ = 0;
	if (!ReadFile(job_->pipe_, buf_, 65536u, &got_, nullptr)) {
		job_->err_ = GetLastError();
		free(buf_);
		return;
	}
	job_->buf_ = buf_;
	job_->len_ = (int32_t)got_;
}
// PIPE_WRITE: blocking WriteFile loop over the payload copy (whole
// message per job — the owner writer loop preserves ordering).
static void hexaPoolExecPipeWrite_(HexaPoolJob_* job_) {
	job_->buf_ = nullptr;
	job_->len_ = 0;
	job_->err_ = 0;
	if (job_->pipe_ == nullptr) {
		job_->err_ = 87;
		return;
	}
	int32_t total_ = 0;
	while (total_ < job_->reqBodyLen_) {
		int32_t want_ = job_->reqBodyLen_ - total_;
		if (want_ > 65536) want_ = 65536;
		unsigned long done_ = 0;
		if (!WriteFile(job_->pipe_, job_->reqBody_ + total_, (unsigned long)want_, &done_, nullptr) || done_ == 0) {
			job_->err_ = GetLastError() != 0 ? GetLastError() : 109;
			break;
		}
		total_ += (int32_t)done_;
	}
	job_->len_ = total_;
}
static size_t hexaPoolWcsLen_(const uint16_t* s_) {
	size_t n_ = 0;
	if (s_ != nullptr) {
		while (s_[n_] != 0) n_++;
	}
	return n_;
}
// HTTP: ONE raw WinHTTP round trip on the worker (the Hexa-side
// httpSingleRequest transliterated — same options/timeouts/flags).
// Redirects are NOT followed here (owner loop follows, like
// httpRequestRaw does around httpSingleRequest). Read-stage failures
// keep sync parity: partial body returns as success. httpStage_
// records 1 open / 2 connect / 3 open-request / 4 send / 5 receive.
static void hexaPoolExecHttp_(HexaPoolJob_* job_) {
	job_->buf_ = nullptr;
	job_->len_ = 0;
	job_->err_ = 0;
	job_->httpStatus_ = 0;
	job_->httpStage_ = 0;
	job_->httpHeadersOut_ = nullptr;
	job_->httpHeadersLen_ = 0;
	void* session_ = nullptr;
	void* conn_ = nullptr;
	void* req_ = nullptr;
	job_->httpStage_ = 1;
	session_ = WinHttpOpen((const uint16_t*)L"Hexa/1.0", 0, nullptr, nullptr, 0);
	if (session_ == nullptr) {
		job_->err_ = GetLastError();
		goto done;
	}
	{
		unsigned long zero_ = 0;
		WinHttpSetOption(session_, 88, &zero_, 4); // REDIRECT_POLICY = never (owner follows)
	}
	WinHttpSetTimeouts(session_, job_->timeoutMs_, job_->timeoutMs_, job_->timeoutMs_, job_->timeoutMs_);
	job_->httpStage_ = 2;
	conn_ = WinHttpConnect(session_, job_->httpHost_, (unsigned short)job_->httpPort_, 0);
	if (conn_ == nullptr) {
		job_->err_ = GetLastError();
		goto done;
	}
	job_->httpStage_ = 3;
	req_ = WinHttpOpenRequest(conn_, job_->httpMethod_, job_->httpPath_, nullptr, nullptr, nullptr, job_->httpSecure_ != 0 ? 0x00800000u : 0u);
	if (req_ == nullptr) {
		job_->err_ = GetLastError();
		goto done;
	}
	job_->httpStage_ = 4;
	if (WinHttpSendRequest(req_, job_->httpHeaders_, (unsigned long)hexaPoolWcsLen_(job_->httpHeaders_), job_->reqBody_, (unsigned long)job_->reqBodyLen_, (unsigned long)job_->reqBodyLen_, 0) == 0) {
		job_->err_ = GetLastError();
		goto done;
	}
	job_->httpStage_ = 5;
	if (WinHttpReceiveResponse(req_, nullptr) == 0) {
		job_->err_ = GetLastError();
		goto done;
	}
	job_->httpStage_ = 6; // reading: failures below keep the partial body (sync parity)
	{
		unsigned long st_ = 0;
		unsigned long stLen_ = 4;
		if (WinHttpQueryHeaders(req_, 19u + 0x20000000u, nullptr, &st_, &stLen_, nullptr) != 0) job_->httpStatus_ = (int32_t)st_;
	}
	{
		unsigned long hcap_ = 32768;
		uint16_t* hbuf_ = (uint16_t*)malloc(hcap_);
		if (hbuf_ != nullptr) {
			unsigned long hlen_ = hcap_;
			int hok_ = WinHttpQueryHeaders(req_, 22, nullptr, hbuf_, &hlen_, nullptr);
			if (!hok_ && GetLastError() == 122uL && hlen_ > hcap_) {
				uint16_t* bigger_ = (uint16_t*)realloc(hbuf_, hlen_);
				if (bigger_ != nullptr) {
					hbuf_ = bigger_;
					hcap_ = hlen_;
					hlen_ = hcap_;
					hok_ = WinHttpQueryHeaders(req_, 22, nullptr, hbuf_, &hlen_, nullptr);
				}
			}
			if (hok_ != 0) {
				job_->httpHeadersOut_ = hbuf_;
				job_->httpHeadersLen_ = (int32_t)hlen_;
				hbuf_ = nullptr;
			}
			free(hbuf_);
		}
	}
	{
		size_t cap_ = 65536;
		size_t used_ = 0;
		unsigned char* buf_ = (unsigned char*)malloc(cap_);
		if (buf_ != nullptr) {
			for (;;) {
				unsigned long avail_ = 0;
				if (WinHttpQueryDataAvailable(req_, &avail_) == 0 || avail_ == 0) break;
				size_t want_ = avail_ > 65536u ? 65536u : avail_;
				if (used_ + want_ > cap_) {
					size_t ncap_ = cap_ * 2;
					while (ncap_ < used_ + want_) ncap_ *= 2;
					unsigned char* nbuf_ = (unsigned char*)realloc(buf_, ncap_);
					if (nbuf_ == nullptr) break;
					buf_ = nbuf_;
					cap_ = ncap_;
				}
				unsigned long got_ = 0;
				if (WinHttpReadData(req_, buf_ + used_, (unsigned long)want_, &got_) == 0 || got_ == 0) break;
				used_ += got_;
			}
			job_->buf_ = buf_;
			job_->len_ = (int32_t)used_;
		}
	}
done:
	if (req_ != nullptr) WinHttpCloseHandle(req_);
	if (conn_ != nullptr) WinHttpCloseHandle(conn_);
	if (session_ != nullptr) WinHttpCloseHandle(session_);
	job_->httpStage_ = job_->err_ != 0 ? job_->httpStage_ : 0;
}
static unsigned long __stdcall hexaPoolWorker_(void*) {
	for (;;) {
		WaitForSingleObject(hexaPoolQueueSem_, 0xFFFFFFFFu);
		hexaPoolLockEnter_();
		HexaPoolJob_* job_ = hexaPoolQueueHead_;
		if (job_ != nullptr) {
			hexaPoolQueueHead_ = job_->next_;
			if (hexaPoolQueueHead_ == nullptr) hexaPoolQueueTail_ = nullptr;
			job_->next_ = nullptr;
		}
		hexaPoolLockExit_();
		if (job_ == nullptr) continue;
		if (job_->op_ == HEXA_POOL_OP_READFILE) hexaPoolExecReadFile_(job_);
		else if (job_->op_ == HEXA_POOL_OP_WRITEFILE) hexaPoolExecWriteFile_(job_);
		else if (job_->op_ == HEXA_POOL_OP_READDIR) hexaPoolExecReaddir_(job_);
		else if (job_->op_ == HEXA_POOL_OP_STAT) hexaPoolExecStat_(job_);
		else if (job_->op_ == HEXA_POOL_OP_HTTP) hexaPoolExecHttp_(job_);
		else if (job_->op_ == HEXA_POOL_OP_PIPE_READ) hexaPoolExecPipeRead_(job_);
		else if (job_->op_ == HEXA_POOL_OP_PIPE_WRITE) hexaPoolExecPipeWrite_(job_);
		else job_->err_ = 87; // unknown op: settle fulfilled, owner reads err_
		// Settle hinge: payload first, state flip last (release store).
		// Always fulfilled in the skeleton — the descriptor's err_ carries
		// failure and the owner-side wrapper throws (owner-thread Error
		// construction; workers never allocate Hexa objects).
		// value_ is the SENTINEL, never the raw buffer pointer: a
		// pointer-as-Any payload gets hexaRef'd by await/.then temp
		// machinery (rc_ lives at +8 — that silently increments payload
		// byte 8). The descriptor is the delivery channel; the promise
		// value is only a completion signal.
		job_->promise_->value_ = (struct Any_*)(size_t)(&HexaNone_);
		job_->promise_->reason_ = nullptr;
		reinterpret_cast<std::atomic<int32_t>*>(&job_->promise_->state_)->exchange(1, std::memory_order_acq_rel);
	}
}
// Logical cores available to this process (affinity-mask popcount, the
// same basis as Node's os.availableParallelism()); 0 if unavailable.
static int hexaPoolLogicalCores_(void) {
	unsigned long long pm_ = 0;
	unsigned long long sm_ = 0;
	if (GetProcessAffinityMask((void*)(int64_t)-1, &pm_, &sm_)) {
		unsigned long long m_ = pm_ != 0 ? pm_ : sm_;
		int n_ = 0;
		while (m_ != 0) {
			n_ += (int)(m_ & 1ULL);
			m_ >>= 1;
		}
		return n_;
	}
	return 0;
}
// Physical cores: one RelationProcessorCore entry per core in
// GetLogicalProcessorInformationEx (only Relationship@0 / Size@4 are
// read — the entry count IS the core count, no inner layout needed).
// 0 if unavailable (caller falls back to the logical count).
static int hexaPoolPhysicalCores_(void) {
	unsigned long len_ = 0;
	GetLogicalProcessorInformationEx(0, nullptr, &len_); // expected to fail, sizes len_
	if (len_ == 0) return 0;
	unsigned char* buf_ = (unsigned char*)malloc(len_);
	if (buf_ == nullptr) return 0;
	int cores_ = 0;
	int ok_ = GetLogicalProcessorInformationEx(0, buf_, &len_);
	if (ok_) {
		unsigned long off_ = 0;
		while (off_ + 8 <= len_) {
			uint32_t rel_ = *(uint32_t*)(buf_ + off_);
			uint32_t sz_ = *(uint32_t*)(buf_ + off_ + 4);
			if (sz_ < 8) break;
			if (rel_ == 0) cores_++; // RelationProcessorCore
			off_ += sz_;
		}
	}
	free(buf_);
	return cores_;
}
// Proof line for pool sizing: stderr (console runs) + `pool.log` next to
// the exe (GUI runs have no console). Appended once per ensure.
static void hexaPoolLogLine_(const char* line_) {
	fprintf(stderr, "%s\n", line_);
	uint16_t wide_[1088];
	unsigned long n_ = GetModuleFileNameW(nullptr, wide_, 1088);
	if (n_ == 0 || n_ >= 1088) return;
	unsigned long cut_ = n_;
	while (cut_ > 0 && wide_[cut_ - 1] != (uint16_t)'\\' && wide_[cut_ - 1] != (uint16_t)'/') cut_--;
	const char* tail_ = "pool.log";
	unsigned long i_ = cut_;
	while (*tail_ != '\0') wide_[i_++] = (uint16_t)(unsigned char)*tail_++;
	wide_[i_] = 0;
	char ansi_[1088];
	if (WideCharToMultiByte(0, 0, wide_, -1, ansi_, (int)sizeof(ansi_), nullptr, nullptr) <= 0) return;
	FILE* f_ = fopen(ansi_, "a");
	if (f_ != nullptr) {
		fprintf(f_, "%s\n", line_);
		fclose(f_);
	}
}
// Lazy pool bring-up on first spawn (spawn entry is owner-thread by design;
// the CAS guard only matters for racing first spawns from multiple owners).
// Worker count (explicit user formula, N = PHYSICAL cores so an 8-core /
// 16-thread Ryzen lands on 16 workers; logical count is logged too):
//   N <= 4 -> 8 (hard floor) | N <= 16 -> 2*N | else N
// HEXA_POOL_WORKERS overrides (1..128).
static void hexaPoolEnsure_(void) {
	// Owner-thread entry by design (spawn called from the creating thread);
	// plain guard — multi-owner first-spawn races are out of skeleton scope.
	if (hexaPoolInited_) return;
	hexaPoolInited_ = 1;
	hexaPoolQueueSem_ = CreateSemaphoreW(nullptr, 0, 1048576, nullptr);
	int logical_ = hexaPoolLogicalCores_();
	int physical_ = hexaPoolPhysicalCores_();
	if (physical_ <= 0) physical_ = logical_;
	if (physical_ <= 0) physical_ = 4;
	int formulaN_ = physical_;
	int want_ = formulaN_ <= 4 ? 8 : (formulaN_ <= 16 ? 2 * formulaN_ : formulaN_);
	const char* e_ = getenv("HEXA_POOL_WORKERS");
	int override_ = 0;
	if (e_ != nullptr) {
		int v_ = atoi(e_);
		if (v_ >= 1 && v_ <= 128) {
			want_ = v_;
			override_ = 1;
		}
	}
	if (want_ < 1) want_ = 1;
	if (want_ > 128) want_ = 128;
	int created_ = 0;
	for (int i_ = 0; i_ < want_; i_++) {
		unsigned long tid_ = 0;
		void* th_ = CreateThread(nullptr, 0, &hexaPoolWorker_, nullptr, 0, &tid_);
		if (th_ != nullptr) {
			created_++;
			CloseHandle(th_);
		}
	}
	char line_[256];
	snprintf(line_, sizeof(line_), "[pool] workers created=%d requested=%d logicalCores=%d physicalCores=%d formulaN=%d branch=%s%s", created_, want_, logical_, physical_, formulaN_, formulaN_ <= 4 ? "floor8" : (formulaN_ <= 16 ? "2N" : "N"), override_ ? " HEXA_POOL_WORKERS-override" : "");
	hexaPoolLogLine_(line_);
}
//#define Any_ void*
//struct String_** Strings_ = nullptr;
//#define Any_ Any_
//#define ConstCharPointer_ const char *
//typedef long LONG;
//typedef int32_t HRESULT;
//typedef unsigned long DWORD;
//typedef unsigned short WORD;
//typedef unsigned char BYTE;
// TODO just use GUID [128bit uint8_t] or uint64_t*
//typedef struct _GUID { DWORD Data1; WORD Data2; WORD Data3; BYTE Data4[8]; } _GUID;
//typedef struct _GUID { uint8_t data[16]; } _GUID;
//typedef _GUID _IID;
//typedef _IID* _REFIID;
#ifdef _WIN32
	// TODO better just HEXA_STDCALL no wait, its just in case if compiler has no
	// If compiler has no __stdcall built-in, then create it
	// TODO maybe __attribute__((stdcall))
	#ifndef __stdcall
		#define __stdcall __stdcall
	#endif
#else
	// TODO is even applicable? what about COM
	#define __stdcall__
#endif
// TODO use actual SEH headers
#define _try
#define _catch(_)
#define _throw(_) {}

// ARC retain/release (D6): plain non-atomic `rc++`/`rc--`, single-threaded
// programs for now (relaxed atomics when threads land). No explicit null
// test: null (0) falls inside the immediate range below. No `rc == 0` test:
// deallocation is the sweep's job (F11), never the decrement site's.
// Immediates (tagged small ints, incl. 0/null — same test as the unboxers)
// carry no header and are skipped.
// ARC retain/release (D6): plain non-atomic counter, single-threaded programs
// for now (relaxed atomics when threads land). Deallocation is the sweep's job
// (F11), never the decrement site's — a release never frees and never inspects
// the counter. Ownership transfers and shape decisions belong to ARC (compile
// time) and to the reflection vtable (run time), never to these two macros.
// HEXA_ASSERT(cond, reason): reflection/runtime invariant check (F10) —
// prints file:line, function name and reason to stderr and CONTINUES (a red
// assert must never take the app down; smoke runs capture stderr). The
// counter is `static` per expansion site, so a hot loop prints at most 16
// lines per site before going quiet. Call-site reasons must stay free of
// braces/backslashes (they live inside Hexa emitter strings).
#define HEXA_ASSERT(cond, reason) do { static int _ha_hits_ = 0; if (!(cond)) { if (_ha_hits_ < 16) { _ha_hits_++; fprintf(stderr, "HEXA_ASSERT %s:%d in %s: %s\n", __FILE__, __LINE__, __func__, (reason)); fflush(stderr); } } } while (0)
// Emitted later by the sweep section (C linkage so the earlier dynGet/
// dynSet asserts below can use it — was `static`, which would clash here).
#ifdef __cplusplus
extern "C" {
#endif
static uint8_t hexaTagIsArray_(const void* tag_);
#ifdef __cplusplus
static HexaPoolJob_* hexaPoolFind_(void* promise_) {
	hexaPoolLockEnter_();
	HexaPoolJob_* found_ = nullptr;
	for (HexaPoolJob_* j_ = hexaPoolAll_; j_ != nullptr; j_ = j_->allNext_) {
		if ((void*)j_->promise_ == promise_) {
			found_ = j_;
			break;
		}
	}
	hexaPoolLockExit_();
	return found_;
}
#endif
// Owner is a plain counter: EVERY counted slot holds a real header, because
// `null` is an object (the `HexaNone_` sentinel, emitted in the Forward
#define hexaRef(p)   ((void)(++(((struct HexaHeader_*)(void*)(p))->rc_)))
#define hexaUnref(p) ((void)(--(((struct HexaHeader_*)(void*)(p))->rc_)))

// ── null sentinel (D2) ──────────────────────────────────────────────────────
// The single representation of `null` for managed (`Foo_*`) and `Any` slots.
// It carries the ordinary instance header, so the two macros above can bump it
// blindly, and it gets its own reflection vtable in the Forward section
// (`toBool` = false, `toString` = "null", field reads = null, writes dropped),
// so dynamic ops answer through reflection instead of null checks.
// `_` (the tag) is installed as the first statement of `HEXA_MAIN` — before
// that, tag 0 means "no reflection" and every dispatch degrades safely.
// 96 bytes of storage: wider than any managed instance header tail we read on a
// `null` receiver (`String.bytes_` sits at offset 40), so a mis-shaped field
// read on a sentinel stays in-bounds and yields 0 instead of adjacent .data.
struct HexaNone_ { const void* _; int32_t rc_; int32_t pad_[20]; };
static struct HexaNone_ HexaNone_ = { nullptr, (int32_t)0, { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } };
// Fill `count` pointer slots with the sentinel — the Hexa-aware `calloc`.
// Used for every storage class whose unset slots are observable:
// `ArrayByValue<T?, N>` (BSS and stack) and raw pointer tables.
static void hexaFillNone_(void** slots, size_t count) {
	void* f_ = (void*)&HexaNone_;
	for (size_t i_ = 0; i_ < count; i_++) slots[i_] = f_;
// Copy a Hexa String's UTF-16 bytes into a fresh malloc'd, NUL-terminated
// buffer (owner thread, while the String is alive); nullptr for empty/null.
// The length is reported separately — WRITEFILE payloads can carry
// embedded NULs and must not rely on the terminator.
static uint16_t* hexaPoolCopyUtf16_(String_* s_, int32_t* lenOut_) {
	*lenOut_ = 0;
	const HexaStringMirror_* sm_ = (const HexaStringMirror_*)s_;
	if (sm_ == nullptr || sm_->bytes_ == nullptr || sm_->length_ <= 0) return nullptr;
	uint16_t* copy_ = (uint16_t*)malloc(((size_t)sm_->length_ + 1) * sizeof(uint16_t));
	memcpy(copy_, sm_->bytes_, (size_t)sm_->length_ * sizeof(uint16_t));
	copy_[sm_->length_] = 0;
	*lenOut_ = sm_->length_;
	return copy_;
}
// Acquire a descriptor + slot promise for `op_` (pool lock HELD on
// return; the caller fills op fields, then hexaPoolCommit_ links the
// descriptor into registry+queue and signals a worker). Slot promise
// reuse: rc_ == 1 means only the slot's own share remains (previous job
// done, owner dropped every reference) — reset in place. Otherwise
// allocate a fresh promise and leave the old one untouched.
static HexaPromiseBase* hexaPoolAcquire_(int32_t op_, HexaPoolJob_** jobOut_) {
	hexaPoolEnsure_();
	hexaPoolLockEnter_();
	HexaPoolJob_* job_ = hexaPoolFree_;
	if (job_ != nullptr) hexaPoolFree_ = job_->next_;
	if (job_ == nullptr) {
		job_ = (HexaPoolJob_*)malloc(sizeof(HexaPoolJob_));
		memset(job_, 0, sizeof(*job_));
	}
	HexaPromiseBase* p_ = job_->promise_;
	if (p_ == nullptr || p_->rc_ != 1) {
		p_ = (HexaPromiseBase*)hexaNewPromiseAny_();
	} else {
		p_->state_ = 0;
		p_->value_ = nullptr;
		p_->reason_ = nullptr;
		p_->rc_ = 2; // slot share + caller share (same convention as starters)
	}
	job_->promise_ = p_;
	job_->op_ = op_;
	job_->buf_ = nullptr;
	job_->len_ = 0;
	job_->err_ = 0;
	job_->statAttrs_ = 0;
	job_->statSize_ = 0;
	job_->statMtimeMs_ = 0;
	job_->pipe_ = nullptr;
	job_->httpPort_ = 0;
	job_->httpSecure_ = 0;
	job_->timeoutMs_ = 0;
	job_->httpStatus_ = 0;
	job_->httpStage_ = 0;
	job_->httpHeadersLen_ = 0;
	job_->reqBodyLen_ = 0;
	free(job_->path_);
	free(job_->content_);
	free(job_->httpMethod_);
	free(job_->httpHost_);
	free(job_->httpPath_);
	free(job_->httpHeaders_);
	free(job_->reqBody_);
	free(job_->httpHeadersOut_);
	job_->path_ = nullptr;
	job_->content_ = nullptr;
	job_->contentLen_ = 0;
	job_->httpMethod_ = nullptr;
	job_->httpHost_ = nullptr;
	job_->httpPath_ = nullptr;
	job_->httpHeaders_ = nullptr;
	job_->reqBody_ = nullptr;
	job_->httpHeadersOut_ = nullptr;
	*jobOut_ = job_;
	return p_;
}
// Link the filled descriptor into the registry + queue, drop the lock,
// and signal one worker (lock must be held on entry).
static void hexaPoolCommit_(HexaPoolJob_* job_) {
	job_->allNext_ = hexaPoolAll_;
	hexaPoolAll_ = job_;
	job_->next_ = nullptr;
	if (hexaPoolQueueTail_ != nullptr) hexaPoolQueueTail_->next_ = job_;
	else hexaPoolQueueHead_ = job_;
	hexaPoolQueueTail_ = job_;
	hexaPoolLockExit_();
	ReleaseSemaphore(hexaPoolQueueSem_, 1, nullptr);
}
// Copy a Hexa Buffer's bytes into a fresh malloc'd buffer (owner thread).
static unsigned char* hexaPoolCopyBuffer_(void* buf_, int32_t* lenOut_) {
	*lenOut_ = 0;
	const HexaBufferMirror_* bm_ = (const HexaBufferMirror_*)buf_;
	if (bm_ == nullptr || bm_->bytes_ == nullptr || bm_->length_ <= 0) return nullptr;
	unsigned char* copy_ = (unsigned char*)malloc((size_t)bm_->length_);
	memcpy(copy_, bm_->bytes_, (size_t)bm_->length_);
	*lenOut_ = bm_->length_;
	return copy_;
}
// Enqueue a path/content pool job; returns the (possibly slot-reused)
// Promise<Any>*. `content_` is only used by WRITEFILE (nullptr otherwise).
static void* hexaPoolEnqueue_(int32_t op_, String_* path_, String_* content_) {
	HexaPoolJob_* job_ = nullptr;
	HexaPromiseBase* p_ = hexaPoolAcquire_(op_, &job_);
	{
		int32_t pathLen_ = 0;
		job_->path_ = hexaPoolCopyUtf16_(path_, &pathLen_);
		if (content_ != nullptr) job_->content_ = hexaPoolCopyUtf16_(content_, &job_->contentLen_);
	}
	hexaPoolCommit_(job_);
	return (void*)p_;
}
// Spawn a pool ReadFile job; returns the (possibly slot-reused) Promise<Any>*.
extern "C" void* hexaPoolReadFileCached_(String_* path_) {
	return hexaPoolEnqueue_(HEXA_POOL_OP_READFILE, path_, nullptr);
}
// Spawn a pool WriteFile job (content copied at enqueue, UTF-8 conversion
// and the write itself on the worker); returns the slot Promise<Any>*.
extern "C" void* hexaPoolWriteFileCached_(String_* path_, String_* content_) {
	return hexaPoolEnqueue_(HEXA_POOL_OP_WRITEFILE, path_, content_);
}
// Spawn a pool Readdir job (packed-entry buffer in buf_); slot promise.
extern "C" void* hexaPoolReaddirCached_(String_* path_) {
	return hexaPoolEnqueue_(HEXA_POOL_OP_READDIR, path_, nullptr);
}
// Spawn a pool Stat job (stat fields on the descriptor); slot promise.
extern "C" void* hexaPoolStatCached_(String_* path_) {
	return hexaPoolEnqueue_(HEXA_POOL_OP_STAT, path_, nullptr);
}
// Spawn ONE raw HTTP round trip (no redirect follow — the Hexa wrapper
// loops). String args are copied at enqueue (owner thread); the body
// Buffer's bytes are copied too. Result: httpStatus_/httpStage_ +
// headersOut_ + body in buf_/len_ (take-result).
extern "C" void* hexaPoolHttpCached_(String_* method_, String_* host_, String_* path_, String_* headers_, void* bodyBuf_, int32_t timeoutMs_, int32_t secure_, int32_t port_) {
	HexaPoolJob_* job_ = nullptr;
	HexaPromiseBase* p_ = hexaPoolAcquire_(HEXA_POOL_OP_HTTP, &job_);
	int32_t dummy_ = 0;
	job_->httpMethod_ = hexaPoolCopyUtf16_(method_, &dummy_);
	job_->httpHost_ = hexaPoolCopyUtf16_(host_, &dummy_);
	job_->httpPath_ = hexaPoolCopyUtf16_(path_, &dummy_);
	job_->httpHeaders_ = hexaPoolCopyUtf16_(headers_, &dummy_);
	job_->reqBody_ = hexaPoolCopyBuffer_(bodyBuf_, &job_->reqBodyLen_);
	job_->timeoutMs_ = timeoutMs_;
	job_->httpSecure_ = secure_;
	job_->httpPort_ = port_;
	hexaPoolCommit_(job_);
	return (void*)p_;
}
// Spawn one blocking pipe read (≤64 KiB); result bytes in buf_/len_.
extern "C" void* hexaPoolPipeReadCached_(int64_t handle_) {
	HexaPoolJob_* job_ = nullptr;
	HexaPromiseBase* p_ = hexaPoolAcquire_(HEXA_POOL_OP_PIPE_READ, &job_);
	job_->pipe_ = (void*)(size_t)handle_;
	hexaPoolCommit_(job_);
	return (void*)p_;
}
// Spawn one blocking pipe write of the Buffer payload copy.
extern "C" void* hexaPoolPipeWriteCached_(int64_t handle_, void* buf_) {
	HexaPoolJob_* job_ = nullptr;
	HexaPromiseBase* p_ = hexaPoolAcquire_(HEXA_POOL_OP_PIPE_WRITE, &job_);
	job_->pipe_ = (void*)(size_t)handle_;
	job_->reqBody_ = hexaPoolCopyBuffer_(buf_, &job_->reqBodyLen_);
	hexaPoolCommit_(job_);
	return (void*)p_;
}
// Owner-side raw-memory helpers for Hexa wrappers (Buffer materialization
// from take-result pointers): plain memcpy/free, no Hexa heap involved.
extern "C" void hexaMemcpyRaw_(int64_t dst_, int64_t src_, int64_t n_) {
	if (dst_ != 0 && src_ != 0 && n_ > 0) memcpy((void*)(size_t)dst_, (const void*)(size_t)src_, (size_t)n_);
}
extern "C" void hexaFreeRaw_(int64_t p_) {
	free((void*)(size_t)p_);
}
extern "C" int32_t hexaPoolResultLen_(void* promise_) {
	HexaPoolJob_* j_ = hexaPoolFind_(promise_);
	return j_ != nullptr ? j_->len_ : 0;
}
extern "C" int32_t hexaPoolResultError_(void* promise_) {
	HexaPoolJob_* j_ = hexaPoolFind_(promise_);
	return j_ != nullptr ? (int32_t)j_->err_ : 87;
}
// READDIR result accessors (owner thread): the packed walk buffer is
// parsed per call — header count, then [len, isDir, name...] records.
static const unsigned char* hexaPoolEntryPtr_(HexaPoolJob_* j_, int32_t idx_, int32_t* lenOut_, int32_t* dirOut_) {
	if (j_ == nullptr || j_->buf_ == nullptr || idx_ < 0) return nullptr;
	int32_t count_ = *(const int32_t*)j_->buf_;
	if (idx_ >= count_) return nullptr;
	const unsigned char* p_ = j_->buf_ + 4;
	for (int32_t i_ = 0; i_ < idx_; i_++) {
		int32_t l_ = *(const int32_t*)p_;
		p_ += 8 + (size_t)(l_ > 0 ? l_ : 0) * sizeof(uint16_t);
	}
	if (lenOut_ != nullptr) *lenOut_ = *(const int32_t*)p_;
	if (dirOut_ != nullptr) *dirOut_ = *(const int32_t*)(p_ + 4);
	return p_ + 8;
}
extern "C" int32_t hexaPoolResultCount_(void* promise_) {
	HexaPoolJob_* j_ = hexaPoolFind_(promise_);
	if (j_ == nullptr || j_->buf_ == nullptr) return 0;
	return *(const int32_t*)j_->buf_;
}
extern "C" int32_t hexaPoolEntryLen_(void* promise_, int32_t idx_) {
	int32_t len_ = 0;
	hexaPoolEntryPtr_(hexaPoolFind_(promise_), idx_, &len_, nullptr);
	return len_;
}
extern "C" int32_t hexaPoolEntryIsDir_(void* promise_, int32_t idx_) {
	int32_t dir_ = 0;
	hexaPoolEntryPtr_(hexaPoolFind_(promise_), idx_, nullptr, &dir_);
	return dir_;
}
// Owner-thread materialization of one entry name (fresh String per call).
extern "C" String_* hexaPoolEntryName_(void* promise_, int32_t idx_) {
	int32_t len_ = 0;
	const unsigned char* nameW_ = hexaPoolEntryPtr_(hexaPoolFind_(promise_), idx_, &len_, nullptr);
	if (nameW_ == nullptr || len_ <= 0) return String_$fromUTF16z_((const uint16_t*)L"");
	// +1 slot: fromUTF16OwnH writes buf[chars] = 0 (terminator) — an
	// exact-size buffer overflows the heap by one uint16 (the readFile
	// materializer in hexaStringFromUtf8Bytes_ already sizes +1).
	uint16_t* copy_ = (uint16_t*)malloc(((size_t)len_ + 1) * sizeof(uint16_t));
	memcpy(copy_, nameW_, (size_t)len_ * sizeof(uint16_t));
	copy_[len_] = 0;
	return String_$fromUTF16Own_(copy_, len_); // adopts copy_
}
// STAT result accessors (owner thread).
extern "C" int32_t hexaPoolStatAttrs_(void* promise_) {
	HexaPoolJob_* j_ = hexaPoolFind_(promise_);
	return j_ != nullptr ? (int32_t)j_->statAttrs_ : 0;
}
extern "C" double hexaPoolStatSize_(void* promise_) {
	HexaPoolJob_* j_ = hexaPoolFind_(promise_);
	return j_ != nullptr ? j_->statSize_ : 0;
}
extern "C" double hexaPoolStatMtimeMs_(void* promise_) {
	HexaPoolJob_* j_ = hexaPoolFind_(promise_);
	return j_ != nullptr ? j_->statMtimeMs_ : 0;
}
// HTTP result accessors (owner thread).
extern "C" int32_t hexaPoolHttpStatus_(void* promise_) {
	HexaPoolJob_* j_ = hexaPoolFind_(promise_);
	return j_ != nullptr ? j_->httpStatus_ : 0;
}
extern "C" int32_t hexaPoolHttpStage_(void* promise_) {
	HexaPoolJob_* j_ = hexaPoolFind_(promise_);
	return j_ != nullptr ? j_->httpStage_ : 0;
}
// Raw headers -> Hexa String (trailing NUL wchars trimmed; the +1 slot
// is for String_$fromUTF16Own_'s terminator write, as in EntryName).
extern "C" String_* hexaPoolHttpHeaders_(void* promise_) {
	HexaPoolJob_* j_ = hexaPoolFind_(promise_);
	if (j_ == nullptr || j_->httpHeadersOut_ == nullptr || j_->httpHeadersLen_ <= 0) return String_$fromUTF16z_((const uint16_t*)L"");
	int32_t chars_ = j_->httpHeadersLen_ / 2;
	while (chars_ > 0 && j_->httpHeadersOut_[chars_ - 1] == 0) chars_--;
	if (chars_ <= 0) return String_$fromUTF16z_((const uint16_t*)L"");
	uint16_t* copy_ = (uint16_t*)malloc(((size_t)chars_ + 1) * sizeof(uint16_t));
	memcpy(copy_, j_->httpHeadersOut_, (size_t)chars_ * sizeof(uint16_t));
	copy_[chars_] = 0;
	return String_$fromUTF16Own_(copy_, chars_); // adopts copy_
}
// Ownership transfer of the result buffer (descriptor keeps no pointer after).
extern "C" int64_t hexaPoolTakeResult_(void* promise_) {
	hexaPoolLockEnter_();
	unsigned char* b_ = nullptr;
	for (HexaPoolJob_* j_ = hexaPoolAll_; j_ != nullptr; j_ = j_->allNext_) {
		if ((void*)j_->promise_ == promise_) {
			b_ = j_->buf_;
			j_->buf_ = nullptr;
			break;
		}
	}
	hexaPoolLockExit_();
	return (int64_t)(size_t)b_;
}
// Recycle the descriptor (frees path/content copies + any untaken buffer;
// the cached slot promise stays for reuse). Buffer already taken is the caller's.
extern "C" void hexaPoolReleaseJob_(void* promise_) {
	hexaPoolLockEnter_();
	HexaPoolJob_* found_ = nullptr;
	HexaPoolJob_** pp_ = &hexaPoolAll_;
	while (*pp_ != nullptr) {
		if ((void*)(*pp_)->promise_ == promise_) {
			found_ = *pp_;
			*pp_ = found_->allNext_;
			break;
		}
		pp_ = &(*pp_)->allNext_;
	}
	if (found_ != nullptr) {
		free(found_->path_);
		free(found_->content_);
		free(found_->httpMethod_);
		free(found_->httpHost_);
		free(found_->httpPath_);
		free(found_->httpHeaders_);
		free(found_->reqBody_);
		free(found_->httpHeadersOut_);
		free(found_->buf_);
		found_->path_ = nullptr;
		found_->content_ = nullptr;
		found_->contentLen_ = 0;
		found_->httpMethod_ = nullptr;
		found_->httpHost_ = nullptr;
		found_->httpPath_ = nullptr;
		found_->httpHeaders_ = nullptr;
		found_->reqBody_ = nullptr;
		found_->reqBodyLen_ = 0;
		found_->httpHeadersOut_ = nullptr;
		found_->httpHeadersLen_ = 0;
		found_->pipe_ = nullptr;
		found_->buf_ = nullptr;
		found_->next_ = hexaPoolFree_;
		hexaPoolFree_ = found_;
	}
	hexaPoolLockExit_();
}
// Owner-thread materialization: UTF-8 bytes -> Hexa String; frees the buffer.
extern "C" String_* hexaStringFromUtf8Bytes_(int64_t ptr_, int32_t len_) {
	unsigned char* buf_ = (unsigned char*)(size_t)ptr_;
	if (buf_ == nullptr || len_ <= 0) {
		free(buf_);
		return String_$fromUTF16z_((const uint16_t*)L"");
	}
	int n_ = MultiByteToWideChar(65001u, 0, (const char*)buf_, len_, nullptr, 0);
	if (n_ <= 0) {
		free(buf_);
		return String_$fromUTF16z_((const uint16_t*)L"");
	}
	uint16_t* w_ = (uint16_t*)malloc(((size_t)n_ + 1) * sizeof(uint16_t));
	MultiByteToWideChar(65001u, 0, (const char*)buf_, len_, w_, n_);
	String_* s_ = String_$fromUTF16Own_(w_, n_); // adopts w_
	free(buf_);
	return s_;
}
#endif // _WIN32
#endif // HEXA_THREAD_POOL
// Sentinel-filling slot allocation (malloc under the hood) — the replacement
// for `calloc` wherever slots hold nullable managed values.
static void* hexaSlotsAlloc(size_t count) {
	void** p_ = (void**)(malloc(count * sizeof(void*)));
	if (p_ == nullptr) return nullptr;
	hexaFillNone_(p_, count);
	return (void*)(p_);
}
// Grow-in-place twin of `hexaSlotsAlloc` (see `resizeSlots<T>` in
// `library/c/c.hexa`): `realloc` + fill ONLY the fresh tail `[oldCount,
// newCount)`. The live head keeps its bit pattern — the block may move, and the
// references move with it (same array, no ownership transfer, so no counter
// traffic). `realloc` failure keeps the old block (leak-safe, never a dangling
// array).
static void* hexaResizeSlots(void** p, size_t oldCount, size_t newCount) {
	void** q_ = (void**)(realloc((void*)(p), newCount * sizeof(void*)));
	if (q_ == nullptr) return (void*)(p);
	if (newCount > oldCount) hexaFillNone_(q_ + oldCount, newCount - oldCount);
	return (void*)(q_);
}
// By-value slots: same contract, zero-filled tail (what `calloc` handed the
// first block); the element size comes from the call site.
static void* hexaResizeScalar(void* p, size_t elemSize, size_t oldCount, size_t newCount) {
	void* q_ = realloc(p, newCount * elemSize);
	if (q_ == nullptr) return p;
	if (newCount > oldCount) memset((char*)(q_) + (oldCount * elemSize), 0, (newCount - oldCount) * elemSize);
	return q_;
}
static HEXA_FORCEINLINE uint64_t hexaHashSeed(void) { return (uint64_t)2166136261; }
// ── rc triage (opt-in: /DHEXA_RC_TRACE) ────────────────────────────────────
// Nothing below is part of the ownership contract; it only NAMES the site when
// the contract is already broken. Shipping builds compile it out entirely (no
// `_ReturnAddress`, no host symbol dependency, no `/alternatename` stub).
#ifdef HEXA_RC_TRACE
#ifdef _MSC_VER
	#include <intrin.h>
	#pragma intrinsic(_ReturnAddress)
	#define HEXA_SITE_ADDR() _ReturnAddress()
#else
	#define HEXA_SITE_ADDR() ((void*)0)
#endif
#ifdef __cplusplus
extern "C" {
#endif
// Emitted later in the TU (`genC.printTagNames`, where `String__$` exists).
// D2/F11: interned `String`s are RETIRED by the sweep (never destroyed), so a
// String's counter is advisory: the intern walk borrows bucket neighbours and
// legitimately drives it below 0. Keep the assert meaningful for everything
// else by exempting strings here — triage only.
static uint8_t hexaTagIsString_(const void* tag_);
// Static / non-sweepable singletons (`_true`/`_false`, `HexaNone_`, the
// 4096-byte env-sentinel store, the BSS int/float box caches — defined later
// in the TU, where their addresses exist): their counters are ADVISORY
// (never registered, never freed), so triage must not report rczero/rcneg on
// them — same policy as the string-tag exemption below.
static uint8_t hexaAddrIsImmortal_(const void* p_);
#ifdef __cplusplus
}
#endif
static void hexaRcCheck_(void* p, int32_t rc_after_, void* caller_) {
	if (hexaAddrIsImmortal_((const void*)p) != (uint8_t)0) return;
	if (rc_after_ < (int32_t)0) {
		if (hexaTagIsString_(((const void**)p)[0]) == (uint8_t)0) {
			HEXA_ASSERT(rc_after_ >= (int32_t)0, "rc went negative: double release (stale value-captured guard or unbalanced transfer)");
			Perfide_OnUnrefNeg(p, caller_);
		}
	}
	if (rc_after_ == (int32_t)0) {
		Perfide_OnUnrefZero(p, caller_);
	}
}
#undef hexaUnref
// #define hexaUnref(p) do { void* _hu_ = (void*)(p); int32_t _hr_ = --(((struct HexaHeader_*)_hu_)->rc_); hexaRcCheck_(_hu_, _hr_, HEXA_SITE_ADDR()); } while (0)
#endif // HEXA_RC_TRACE
static void hexaUnrefPromise_(void* p_) { hexaUnref(p_); }
// D4 scope guard: `DeferRefDec` lowers to one of these per retained value
// (constructed where ArcInserter put the Defer, destructs at block exit —
// normal returns AND C++ unwinding both release, D5). Trivial
// non-throwing ctor keeps the inc-to-guard window empty by construction.
// C++ only: pure-C targets use the inline best-effort form (F4.4).
#ifdef __cplusplus
namespace {
struct HexaDeferDec_ { void* o_; HEXA_FORCEINLINE HexaDeferDec_(void* o): o_(o) {} HEXA_FORCEINLINE ~HexaDeferDec_() { hexaUnref(o_); } };
// Pointer-captured guard (genC prints it for plain Ident operands): releases
// the value the VARIABLE holds at scope exit, not the construction snapshot.
// ARC pairs a declaration guard with per-assignment temp guards (`x = e`
// already releases the old share at block end), so a snapshot guard would
// double-release the FIRST value (rc drains toward 0 → the sweep frees live
// objects) while the LAST value leaked. Fields/exps keep the snapshot form
// (an overwritten field's old share is what must die).
struct HexaDeferDecPtr_ { void** p_; HEXA_FORCEINLINE HexaDeferDecPtr_(void** p): p_(p) {} HEXA_FORCEINLINE ~HexaDeferDecPtr_() { hexaUnref(*p_); } };
} // namespace (ARC scope guards are TU-internal C++)
#endif

// COM interop DEL
struct IUnknown_ {
//	// IUnknown interface
//	virtual HRESULT __stdcall__ QueryInterface_(_REFIID riid, void **ppvObject) const {
//		*ppvObject = nullptr;
//		return 0;
//	};
//	virtual uint32_t __stdcall__ AddRef_() { return 0; };
//	virtual uint32_t __stdcall__ Release_() { return 0; };
};

// Types DEL
//String_* String__object_Object_ = nullptr;
//struct _Any_ : IUnknown_ {
//	uint32_t rc_ = 0;
	// IUnknown interface
	/*virtual HRESULT __stdcall__ QueryInterface_(_REFIID riid, void **ppvObject) const {
		*ppvObject = nullptr;
		return 0;
	}
	virtual uint32_t __stdcall__ AddRef_() {
		this->rc_++;
		return this->rc_;
	}
	virtual uint32_t __stdcall__ Release_() {
		this->rc_--;
		return this->rc_;
	}
	virtual void Free_() {
		// Should be virtual
	}
		// Reflection
		// Set field
//		virtual Any_* var_(String_* name_, Any_* value_) { return (Any_*)0; };
		// Get field
//		virtual Any_* let_(String_* name_) { return (Any_*)0; };
//		virtual String_* toString_() { return (String_*)0; }; // TODO '[object Object]'
		// []
//		virtual Any_* get_(int32_t index_) {};
		// []=
//		virtual Any_* set_(int32_t index_, Any_* value_) {};
		// As in JavaScropt: true if object exists
//		virtual uint8_t _toBool() { return 1; };
//		virtual int32_t _toInt() { return 0; };
//		virtual double _toFloat() { return 0.0; };
	operator String_*() const {
		printf("Any_ String_*()");
		//return Strings_[4];
		//String__object_Object_;
		return this->toString_();
	}

	virtual String_* toString_() const {
		//printf("Any_ String_* toString_()");
		//return String__object_Object_;
		return Strings_[4];
	}*/
//};

//template <typename T>
//struct Any : Any_ {
//	T value = 0;
//	static Any<T> from(T src) {
//		Any<T> result;
//		result.value = src;
//		return result;
//	}
//};
//
//// Primitives as Any
//struct AnyInt32 : Any_ {
//	int32_t value = 0;
//	AnyInt32 () {};
//	virtual String_* toString_() const {
//		// TODO ARC & string gen
//		return Strings_[4];
//	}
//};
//
//struct AnyTrue : Any_ {
//	AnyTrue () {};
//	virtual String_* toString_() const {
//		// TODO ARC
//		return Strings_[1];
//	}
//};
//
//struct AnyFalse : Any_ {
//	AnyFalse () {};
//	virtual String_* toString_() const {
//		// TODO ARC
//		return Strings_[0];
//	}
//};
//
// Dummy values

// Just empty global single object, used to convert
// normal functions to closures without unnecessary
// actual closure allocation
//struct _Dummy {
//	virtual uint32_t __stdcall__ AddRef_() {/*nothing*/};
//	virtual uint32_t __stdcall__ Release_() {/*never deallocated*/};
//};
//struct Any_ _dummy;
// Note global instance is defined here, but
// should be created in main function

// So `==` works
//AnyTrue* _true = new AnyTrue();
//AnyFalse* _false = new AnyFalse();

struct AnyTrue { const void* _; int32_t rc_; };
static struct AnyTrue _true;
struct AnyFalse { const void* _; int32_t rc_; };
static struct AnyFalse _false;
static struct Any_* _bool[3] = {(struct Any_*)&_false, (struct Any_*)&_true, (struct Any_*)&HexaNone_};
static struct Any_* Any_fromBool(const uint8_t this_) {
	return _bool[this_];
}

// Just {}, allows new fields adding via reflection
// NOTE `struct Object_` is emitted by the generated code (class `Object`) —
// a duplicate definition here would be C2011, so no struct in the prologue

#if 0
	extern "C++" { DEL
	template <typename T>
	// Only for basic types! DO *NOT* USE AS POINTER!!!
//	try!global var+stack save\restore!+goto/defer early ret
//arena: set malloc ptr as a struct field before new()
	//fast value-type optionals (int as int64->struct with conversion operator and .unwrap())
	struct null_ {
		T this_;
		uint8_t nullptr_;
		// let i: Int? = null
		//null_() { this.has_ = 0; };
		// let i: Int? = 123
		//null_(T set_) { this.value_ = set_; this.has_ = 1; };
		// let i: Int? = v
		//T operator null_<T>(T value_) {
		//	return
		//}
		//T* operator null_<T>(T value_) {
		//	return
		//}
		//operator T*() { return &this->value_; };
		// ^ makes sense? any difference vs var i; &i; at all? cause should result in same ptr
		// waaaaait... what sense of ptr* tu Null<T>? tag is not updated!
		// should be just ptr* to T
		/*null_ &this_, */
		uint8_t operator == (std::nullptr_t) {
			return this->nullptr_ == 1;
		};
		uint8_t operator != (std::nullptr_t) {
			return this->nullptr_ != 1;
		};
		//uint8_t operator != (null_ &this_, std::nullptr_t) {
		//	return this_->has_ == 0;
		//}
	};};
#endif

//template <typename T> DEL
//struct Null {
//	T value_;
//	bool has_ : 1;
//
//	bool operator == (Null<T> &v) const {
//		if (v.has_ && has_ && v.value_ == value_) return true;
//		if (!v.has_ && !has_) return true;
//		return false;
//	};
//
//	bool operator != (Null<T> &v) const {
//		return !(*this == v);
//	};
//
//	bool operator == (T v) const {
//		if (!has_) return false;
//		return value_ == v;
//	};
//
//	bool operator != (T v) const {
//		if (!has_) return true;
//		return value_ != v;
//	};
//
//	operator T() const {
//		if (!has_) return 0;
//		return value_;
//	}
//
//	//explicit operator T() const {
//	//    if (!has_) return 0;
//	//	return value_;
//	//}
//
//	operator T*() const {
//		if (!has_) return nullptr;
//		return &value_;
//	}
//
//	//explicit operator T*() const {
//	//    if (!has_) return nullptr;
//	//	return &value_;
//	//}
//
//	bool demo() {
//		Null<T> a;
//		Null<T> b;
//		return a == b;
//	};
//
//	bool demo2() {
//		Null<T> a;
//		Null<T> b;
//		T c = 0;
//		return a != b && (a != c) && (a == c);
//	};
//};
//
// TODO generate from @primitiveType
//typedef Null<int32_t> struct Null$Int32;
//typedef Null<double> struct Null$Float64;

// The idea here is zero-cost conversion of integer to optional
// Impossible 32-bit value is "null"
// TODO 0x instead of 0b for compiler compat
#define uint32_t$ uint64_t
#define uint32_t$null (uint64_t)0b1111111111111111111111111111111111111111111111111111111111111111ULL

#define int32_t$ int64_t
#define int32_t$null (int64_t)0b1111111111111111111111111111111111111111111111111111111111111111LL

#define uint16_t$ uint32_t
#define uint16_t$null (uint32_t)0xFFFFF

#define int16_t$ int32_t
#define int16_t$null (int32_t)0xFFFFF

#define uint8_t$ uint16_t
#define uint8_t$null (uint16_t)0xFFF

#define int8_t$ int16_t
#define int8_t$null (int16_t)0xFFF

#define Bool_ uint8_t
//#define Array_$int32_t_ Array_$Int_
//#define Array_$int32_t_$new_ Array_$Int_$new_
//#define Array_$int32_t_$from_ Array_$Int_$from_

// The first bit is a sign bit, so nullable is `second bit equals 1`
//#define int32_t$null (int64_t)0b1100000000000000000000000000000000000000000000000000000000000000LL
//#define int32_t$null$ (int64_t)0b0100000000000000000000000000000000000000000000000000000000000000LL
//struct Null$Int32 {
//	int32_t value_;
//	uint8_t has_;
//};
//typedef struct Null$Int32 Null$Int32;
struct Null$Float64 {
	double value_;
	uint8_t has_;
};
typedef struct Null$Float64 Null$Float64;

// TODO maybe there some bit-exact sentinel that can be used as null?
// if ((uint32_t*)value)[0] != sentinel { non null }
struct Null$Float32 {
	float value_;
	uint8_t has_;
};
typedef struct Null$Float32 Null$Float32;

// TODO static + att visibility(hidden)
static uint8_t equalNull$Float32(Null$Float32 a, Null$Float32 b) {
	if (a.has_ && b.has_ && a.value_ == b.value_) return 1;
	if ((a.has_ + b.has_) == 0) return 1;
	return 0;
}

struct Null$UInt64 {
	uint64_t value_;
	uint8_t has_;
};
typedef struct Null$UInt64 Null$UInt64;

// TODO unit test this carefully
// TODO move this to `class UInt64`? Or, create new `@keep @struct @byValue class NullUInt64`
static uint8_t equalNull$UInt64(Null$UInt64 a, Null$UInt64 b) {
	// if (a.has_ == 0 && b.has_ == 0) return 1;
	//if (a.has_ != b.has_) return 1;
	// TODO short-circuit version `(a.has_ + b.has_ + (uint8_t)(a.value_ == b.value_)) == 3` + cache `a.has_ + b.has_`
	if (a.has_ && b.has_ && a.value_ == b.value_) return 1;
	// if (!a.has_ && !b.has_) return true;
	if ((a.has_ + b.has_) == 0) return 1;
	return 0;
}

// This is done to not evaluate `value` twice (also useful for ABI)
// TODO consider adding meta-block unroll
	return (Null$UInt64){value, (uint8_t)(value != 0)};
static Null$UInt64 toNull$UInt64(uint64_t value) {
	// NOTE no compound literal `(Null$UInt64){...}` — C4576 in C++ mode
	Null$UInt64 result;
	result.value_ = value;
	result.has_ = (uint8_t)(value != 0);
	return result;
}

struct Null$Int64 {
	// TODO fat value? aka inline struct, but what about return from function?
	int64_t value_;
	uint8_t has_;
};
typedef struct Null$Int64 Null$Int64;
// TODO conversion methods

//namespace std {
//    void __throw_bad_function_call() {}
//}

// Functions
//String_* String_fromUTF8z(const char* this_) {
//	//String_* result = (String_*)malloc(sizeof(String_) + strlen(this_));
//	return (String_*)0;
//};
//String_* String_fromInt(const int32_t this_) {
//	return Strings_[2];
//};
//String_ String__empty_;
//String_* String__empty_; // Root
//String_* String__null_;

// TODO just force register as Strings_[0] = 'false', etc, to reuse that global array
//String_* String__false_true_null_[3] = {nullptr, nullptr, nullptr};
//	// TODO actual concat
//	// TODO ARC here
//	String_* left = a_? a_->toString_() : Strings_[2];
//	String_* right = b_? b_->toString_() : Strings_[2];
//	//if (a_) return a_->toString_();
//	//if (b_) return b_->toString_();
//	return Strings_[2]; // "null"
//	//return (String_*)a_;
//	//String_* sa_ = (a_ == (Any_*)0)? String__null_ : a_->toString_();
//	//String_* sb_ = (b_ == (Any_*)0)? String__null_ : b_->toString_();
//	//return String__null_;
//};
//String_* String_combine(int32_t a_, Any_* b_) { // overloads
//	//String_* sa_ = (a_ == $null)? String__null_ : a_->toString_();
//	String_* sb_ = (b_ == $null)? String__null_ : b_->toString_();
//	return String__null_;
//};
//struct Array_* Array_from(void* stub, ...) {
//	return (struct Array_*)0;
//};
// name, value, name, value
// NOTE returns `Any_*` — object literals are passed around as `Any`
static struct Any_* Object_from(void* stub, ...) {
	return (struct Any_*)0;
};
// key, value, key, value
static struct Any_* Map_from(void* stub, ...) {
	return (struct Any_*)0;
};

//uint32_t Any_::AddRef_() {
//	// return InterlockedIncrement(&m_lRefCount);
//	//return ++this->rc_;
//	return this->rc_;
//};
//
//uint32_t Any_::Release_() {
//	/*
//	uint32_t  ulCount = InterlockedDecrement(&m_lRefCount);
//	if(0 == ulCount)
//	{
//		delete this;
//	}
//	return ulCount;
//	*/
//	//return --this->rc_;
//	return this->rc_;
//};
//
//HRESULT Any_::QueryInterface_(_REFIID riid, void **ppvObject) {
//	/*
//	if (riid == __uuidof(IUnknown) ||
//		riid == __uuidof(IDispatch) ||
//		riid == __uuidof(IScheduler))
//	{
//		*ppvObj = this;
//	}
//	else
//	{
//		*ppvObj = NULL;
//		return E_NOINTERFACE;
//	}
//	AddRef_();
//	return NOERROR;
//	*/
//	*ppvObject = nullptr;
//	return 0;
//};
//
// Allows to avoid making Null<Bool> as structure or pointer
// TODO move to hexa.h for using hexa dlls from c
// struct A : T {} type wrapper instead of @distinct, @inline and @trait
// Opt guide: Boolean takes 8 bit both Bull and Bull? 2 is a special value,,
//#define $true 1
//#define $false 0
//#define $bool_null 2
//#define Bool$Null_true 1
//#define Bool$Null_false 0
//#define Bool$Null_null 2
static struct Any_* Any_fromInt(const int32_t this_) {
	// Cache special cases like 0 1 -1
	return (struct Any_*)0;
}

// `Float` as `Any` boxing (Phase 1: no-op placeholder per D2/F2)
static struct Any_* Any_fromFloat(const double this_) {
	return (struct Any_*)0;
}
//#define String_op String_* operator + (String_ *right) { return $null; }
//String_* operator + (String_ left, String_ *right) {
//    return $null;
//};
//operator int32_t*(int32_t &this_) {
//	return this_;
//};
// End of runtime code under MIT license

// wchar_t is UTF-16LE with -fshort-wchar
_Static_assert(sizeof(wchar_t) == 2, "bad wchar_t sizeof");
