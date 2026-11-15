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
extern "C" inline void hexaPumpResumes() noexcept {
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
}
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
