#pragma once
#include <stdint.h>
#include <stddef.h>
#if defined(SEN_STATIC_FIXTURE)
# define SEN_API
#elif defined(_WIN32)
# if defined(SEN_RUNTIME_BUILD)
#  define SEN_API __declspec(dllexport)
# else
#  define SEN_API __declspec(dllimport)
# endif
#else
# define SEN_API __attribute__((visibility("default")))
#endif
#ifdef __cplusplus
extern "C" {
#endif
/* ABI 1: trusted, serialized host only. No game injection or input hooks.
 * All pointer arguments remain valid for the call; strings are UTF-8, IDs
 * are session-local. Flags must be 0/1; stress=-1 means unavailable. */
typedef struct sen_runtime sen_runtime;
typedef struct { uint64_t id; unsigned enemy,hp,max_hp,rank; int stress; } sen_unit;
typedef struct { uint64_t id,actor,target; unsigned slot,intent,supported,level; const char* hero; const char* skill; } sen_action;
typedef struct { uint64_t session,revision,turn,room,actor; const sen_unit* units; size_t unit_count; const sen_action* actions; size_t action_count; } sen_frame;
typedef struct { uint64_t id,capability,actor,target; unsigned slot; } sen_command;
/* Unified scene input: exactly one frame pointer must be non-null.
 * Expedition facts are trusted adapter observations, flags 0/1.
 * Empty menus are valid observations but cannot produce plans.
 * Expedition commands have actor=slot=0; source scene identifies action kind. */
enum { SEN_SCENE_DUNGEON=1, SEN_SCENE_LOOT=2 };
typedef struct { uint64_t id,target; unsigned known,safe,advances_goal,visited,fits_without_discard,value; } sen_expedition_option;
typedef struct { uint64_t session,revision,turn,room; unsigned scene; const sen_expedition_option* options; size_t option_count; } sen_expedition_frame;
typedef struct { const sen_frame* combat; const sen_expedition_frame* expedition; } sen_scene_frame;
SEN_API int sen_observe_scene(sen_runtime* runtime,const sen_scene_frame* frame);
SEN_API int sen_reconcile_scene(sen_runtime* runtime,const sen_scene_frame* fresh);
SEN_API int sen_handback_scene(sen_runtime* runtime,const sen_scene_frame* fresh);
SEN_API int sen_poll_scene(sen_runtime* runtime,const sen_scene_frame* fresh,sen_command* output);
SEN_API int sen_confirm_scene(sen_runtime* runtime,uint64_t command,unsigned drained,unsigned confirmed,const sen_scene_frame* after);
SEN_API unsigned sen_abi(void);
SEN_API sen_runtime* sen_create(uint64_t session,uint64_t campaign,const char* archive,const char* base_content);
SEN_API void sen_destroy(sen_runtime* runtime);
SEN_API int sen_observe(sen_runtime* runtime,const sen_frame* frame);
SEN_API int sen_operator(sen_runtime* runtime,const char* command);
/* Explicit human acknowledgement with a freshly captured trusted combat frame.
 * Reconcile an uncertain action or interrupted archive; never replay it.
 * Handback returns to PAUSED, not AI. /play is a separate operator command.
 * Both reject a pending undrained action. */
SEN_API int sen_reconcile(sen_runtime* runtime,const sen_frame* fresh);
SEN_API int sen_handback(sen_runtime* runtime,const sen_frame* fresh);
/* Bit flags for renderer controls. A flight must drain before human input.
 * Zero denotes an invalid runtime. These are additive ABI 1 exports. */
enum { SEN_PAUSED=1, SEN_AI=2, SEN_HUMAN=4, SEN_PENDING=8,
       SEN_RECOVERY=16, SEN_MEMORY_FAULT=32, SEN_AWAITING_PRESENTATION=64 };
SEN_API unsigned sen_status(sen_runtime* runtime);
/* Prototype deterministic linear policy, NOT trained neural inference. */
SEN_API uint64_t sen_plan(sen_runtime* runtime,unsigned pace_ms);
/* Renderer path: return capability and write its narrator log sequence on success.
 * Render that line visibly (e.g. in the conversation panel), then acknowledge
 * exactly that sequence. The reading interval starts at acknowledgement.
 * No acknowledgement, stale/cancelled plan or expired deadline: no dispatch.
 * Legacy sen_plan remains a combat-only timer development interface.
 * sen_plan_visible and sen_preview_presented also support expedition scenes.
 * Tokens are session-local; discard them on runtime destruction. */
SEN_API uint64_t sen_plan_visible(sen_runtime* runtime,unsigned pace_ms,uint64_t* sequence);
SEN_API int sen_preview_presented(sen_runtime* runtime,uint64_t sequence);
/* Returns 1 and a journaled command only when ready; 0 otherwise. */
SEN_API int sen_poll(sen_runtime* runtime,const sen_frame* fresh,sen_command* output);
SEN_API int sen_confirm(sen_runtime* runtime,uint64_t command,unsigned drained,unsigned confirmed,const sen_frame* after);
/* Returns 1 when the narrator bubble exists, with alpha and UTF-8 text. */
SEN_API int sen_bubble(sen_runtime* runtime,char* text,size_t capacity,float* opacity);
/* Bounded session-local conversation history. Return next sequence > after,
 * or 0 (no line, bad arguments, or insufficient capacity). Start at 0.
 * A sequence gap means older lines were evicted; reset cursor on new runtime.
 * On failure output buffers are unchanged. Channels select renderer fonts. */
enum { SEN_LOG_NARRATOR=0, SEN_LOG_OPERATOR=1, SEN_LOG_SYSTEM=2 };
SEN_API uint64_t sen_log_next(sen_runtime* runtime,uint64_t after,unsigned* channel,char* text,size_t capacity);
#ifdef __cplusplus
}
#endif
