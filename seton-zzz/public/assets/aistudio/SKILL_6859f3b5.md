---
name: dumplab-dump-intelligence
description: Connect to a DumpLab v2 MCP server to reverse-engineer IL2CPP v25 game dumps without IDA — search 100k+ classes in milliseconds, see the owning assembly/image on every function, trace machine-code xrefs, read [Context] / [Interop] / MethodSpec / ParameterDefaultValues / generic constraints, inspect semantic roles and IFix patches, and disassemble or pattern-scan the raw GameAssembly binary. Use whenever the user gives you a DumpLab MCP URL (trycloudflare.com/mcp or localhost:8765/mcp) or asks about an IL2CPP dump, RVAs, offsets, hook targets, or game internals.
---

# DumpLab v2 — IL2CPP v25 Dump Intelligence over MCP (56 Tools)

## 1. What this gives you

DumpLab is a local MCP server running next to the user's **v25 max-dump workspace** (with backward compatibility for v24/v23/Il2CppDumper dumps). Everything is indexed in SQLite/FTS5 and joined on **RVA**, **token**, and **assembly image**:

- **`dump_max_v25.cs`** (~470 MB) — Full IL2CPP dump with:
  - **175 decrypted Image/Assembly headers** (`// Image 0: mscorlib.dll - 0` … `Image 174: Assembly-CSharp-firstpass.dll - 100781`)
  - **0 `Generic{ID}` placeholders** (full `gcTbl` & `.rdata` `Il2CppGenericInst*` resolution)
  - Real generic parameters (`<in T>`, `<out TResult>`) and `where` constraints (`struct`, `class`, `new()`, interfaces)
  - **`ParameterDefaultValues`** (`= 0`, `= false`, `= null`, `= default`, `= "..."`)
  - **`MethodSpecs`** (`| specs N [...]`) & **`[Interop]`** annotations (`pinvoke=0x... marshalTo=0x... marshalFrom=0x...`)
  - Per-method **`[Context]`** blocks (callers, callees, register-tracked `[this]->[+0x..]` chains, string literals, struct offsets, magic constants, `[Getter/Setter]`, `[UnityCallbacks]`, `[Coroutine]`, `[Hub]`/`[Leaf]`, `[IFix]`)
- **`assemblies_manifest.json`** — All 175 assemblies with `index`, `name`, `tdStart..tdEnd`, `typeCount`, `fieldStart`, `methodStart`, `entryPoint`, `flags`, `pkt`, `refCount`
- **`symbol_intel.json` & `semantic_index.json`** — Semantic roles, `[Alias Hints]`, backing-field links, IFix hotfix patches, `structHash`, detected singletons, and Protobuf/network messages
- **`xref_context.json`** (~223 MB) — Pre-scanned machine-code call/string xrefs
- **`dump_max_v25_literals.txt` / `_usage.tsv` / `_images.txt` / `_raw.txt`** — String literals (`RVA<TAB>string`), metadata usage, and raw diagnostics
- **`unity_world.json`** — Extracted Unity tags, layers, assemblies, scenes, and runtime hierarchies
- **`il2cpp.h`** (~27 MB) — C struct definitions for IL2CPP types
- **Optional raw binary** (`GameAssembly.dll` / `libil2cpp.so`) — Hex view, AOB byte-pattern scanning, Capstone x64 disassembly, direct-call tracing

---

## 2. Connecting & First Call

The user provides either:
- **Local:** `http://127.0.0.1:8765/mcp`
- **Tunnel:** `https://<id>.trycloudflare.com/mcp` + Bearer token

Configure as a streamable-HTTP MCP server:
```json
{
  "mcpServers": {
    "dumplab": {
      "url": "http://127.0.0.1:8765/mcp",
      "headers": { "Authorization": "Bearer <TOKEN>" }
    }
  }
}
```

**Always call `dumplab_status()` first.**
- It shows which dumps, workspaces, and binaries are already loaded (`active_dump`, `active_ws`, row counts).
- If nothing is loaded, call `load_workspace(folder)` (if the user gave a folder path) or ask the user to load it in the DumpLab GUI.
- Note: `load_workspace(folder, with_xrefs=False)` loads `[Context]` + literals + companions quickly; pass `with_xrefs=True` when you need full machine-code `who_calls` / `call_path` tracing.

---

## 3. Complete Tool Reference (All 56 Tools)

### A. Status, Loading & Health (5 tools)
| Tool | Signature / Key Args | When & How to Use |
|---|---|---|
| `dumplab_status` | `()` | **Call first.** Shows loaded dumps, workspaces, binaries, and active defaults. |
| `list_dumps` | `()` | List all loaded SQLite dump indexes and their counts. |
| `load_dump` | `(dump_path, name="", flavor="")` | Index a single `dump.cs` (v25/v24/v23/Il2CppDumper) or `dump.json`. |
| `load_workspace` | `(folder, name="", with_xrefs=True)` | Index a v25 workspace folder (`dump_max_v25.cs` + companions; automatically prefers v25 over v24 if both exist). |
| `dump_health` | `(dump="")` | Self-check: counts of `token=0`, missing RVAs, `Generic{N}` placeholders, parser warnings. Call if results look incomplete. |

### B. Unified & Core Symbol Search (14 tools)
*Every method, field, property, event, and enum hit includes **`image`** (the owning assembly DLL, e.g. `Assembly-CSharp.dll`, `mscorlib.dll`, `UnityEngine.CoreModule.dll`) so you always know which module owns a symbol.*

| Tool | Signature / Key Args | When & How to Use |
|---|---|---|
| `search` | `(query, scopes="", limit=50, regex=False, kind="", exact=False, dump="")` | **Best starting search.** `scopes` comma-separated from `type,field,method,prop,event,enum,literal,ctx`. Space-separated terms are AND-ed. Numeric queries (`5`, `0x5`, `-1`) also match enum values. |
| `search_types` | `(query, limit=30, kind="", dump="")` | Find classes/structs/enums/interfaces (`kind` filter optional). Also surfaces enums owning matching members. |
| `get_type` | `(full_name, as_text=False, dump="")` | Full class layout: `image`, fields + offsets + `static_off` + `live` + defaults, methods + RVA/VA/token/slot, props, events, enums, vtable, `where` constraints, `[Interop]` attrs. Use `as_text=True` for C#-style dump view. |
| `search_fields` | `(query, limit=40, dump="")` | Multi-term AND search across field names, types, and owner; returns `offset`, `static_off`, `token`, `image`. |
| `search_methods` | `(query, limit=40, dump="")` | Multi-term AND search across method name, return type, params, and owner; returns `rva`, `rva_hex`, `token`, `slot`, `image`. |
| `search_literals` | `(query, limit=40, dump="")` | Search string literals indexed in the dump. |
| `search_enums` | `(query, limit=40, dump="")` | Search enum type/member names or numeric values. |
| `enum_values` | `(enum_name, dump="")` | Full value table (`name`, `value`, `hex`, `underlying`, `is_flags`) for an enum. **Always check enums before guessing state/type IDs.** |
| `enum_by_value` | `(value, limit=50, dump="")` | Reverse enum lookup: given `5`, `-1`, or `0x10`, find all matching enum members. |
| `near_type` | `(full_name, radius=5, dump="")` | **Surroundings trick:** returns neighboring types in metadata order (`tdIdx ± radius`) — critical for finding related obfuscated classes in the same feature cluster. |
| `who_owns_field` | `(field_name, dump="")` | Find all types declaring a field matching `field_name` (includes `image`). |
| `who_owns_method` | `(method_name, dump="")` | Find all types declaring a method matching `method_name` (includes `image`). |
| `enum_owners_of_method` | `(method_name, dump="")` | Group all overloads of `method_name` by owning class — essential to pick the exact hook target when many classes share `Update`, `OnHit`, etc. |
| `find_by_token` | `(token, dump="")` | Resolve metadata token (`0x06..` method, `0x04..` field, `0x02..` type, or property hash) with owning type and `image`. |

### C. Image / Assembly & v25 Metadata Intelligence (7 tools)
| Tool | Signature / Key Args | When & How to Use |
|---|---|---|
| `list_images` | `(query="", limit=200, dump="")` | List all assemblies/images directly from the indexed `dump.cs` (`image`, `type_count`, `method_count`, `field_count`, `td_min..td_max`). Works even without `assemblies_manifest.json`. |
| `search_methods_in_image` | `(image, query="", limit=50, dump="")` | Search functions scoped to a specific assembly/DLL (e.g. `image="Assembly-CSharp"` or `"UnityEngine.CoreModule"`). Prevents noise from `mscorlib.dll` / `System.*`. |
| `find_interop_types` | `(query="", limit=50, dump="")` | Find `[Interop]` P/Invoke, COM, and native marshaling types with `pinvoke`, `marshalTo`, `marshalFrom` RVAs and `image`. |
| `find_param_defaults` | `(query="", limit=50, dump="")` | Find methods with decoded `ParameterDefaultValues` (`= 0`, `= false`, `= null`, `= default`, `= "..."`), returning signature, `owner`, `image`, and `rva`. |
| `search_generic_constraints` | `(query="", limit=40, dump="")` | Find generic types carrying `where T : ...` constraints (`struct`, `class`, `new()`, interfaces), showing `full_name`, `where`, `image`, `td_idx`. |
| `search_by_vtable_slot` | `(method_name_or_slot, limit=50, dump="")` | Find all classes/overrides for a vtable slot number or virtual method name (with `owner`, `image`, `slot`, `rva`). |
| `resolve_rva_batch` | `(rvas, dump="", workspace="")` | Batch-resolve comma/space-separated RVAs (`"0x18B0E0, 0x19C100"`) to `name`, `owner`, `image`, `signature`, `token`, and `[Context]` in one call. |

### D. Workspace, Xref & Companion Intelligence (12 tools)
| Tool | Signature / Key Args | When & How to Use |
|---|---|---|
| `workspace_files` | `(workspace="")` | Show detected workspace files (`cs`, `xref`, `literals`, `usage`, `images`, `raw`, `unity`, `semantic`, `assemblies`, `intel`, `il2cpp_h`) and counts. |
| `method_context` | `(rva_or_method, workspace="", dump="")` | **Primary deep-dive tool.** Returns method metadata + `image`, `[Context]` block (callers, callees, register chains, strings, struct offsets, constants, `[Specs]`), literals, and machine-code callers/callees/strings. |
| `who_calls` | `(rva_or_method, workspace="", dump="")` | Reverse xref: merges `[Context]` callers + `xref_context.json` edges and resolves each caller's `name`, `owner`, `image`, and `signature`. |
| `who_does_it_call` | `(rva_or_method, workspace="", dump="")` | Forward xref: merges `[Context]` callees + `xref_context.json` edges with `name`, `owner`, `image`, and `signature`. |
| `call_path` | `(from_method, to_method, max_depth=4, workspace="", dump="")` | BFS on machine-code call graph (direct calls) from RVA A to RVA B; returns `path` + `resolved_path` (with `name`, `owner`, `image` per hop). |
| `find_string_users` | `(text, workspace="", dump="")` | Trace UI text / log string → all methods using it (from `literals.txt`, `[Context]`, and `xref_context.json`). |
| `magic_constants` | `(value, workspace="", limit=30)` | Find methods referencing a specific hex/numeric constant (e.g. `0x3E8`, `1.75`). |
| `unity_world` | `(key="")` | Query `unity_world.json` (`key=""` for summary; or `tags`, `layers`, `assemblies`, `scenes`, `singletons`, `hierarchies`). |
| `grep_workspace` | `(pattern, file="usage", limit=30, workspace="")` | Regex search across `usage` (`_usage.tsv`), `images` (`_images.txt`), `raw` (`_raw.txt`), `il2cpp_h` (`il2cpp.h`), or `dumper` (`.lua`). |
| `il2cpp_struct` | `(type_name, workspace="", limit=60)` | Extract C struct definition from `il2cpp.h`. |
| `mod_targets` | `(domain="", dump="", workspace="", limit=25)` | Cheat/mod scout: ranked field + method leads for a domain (`health`, `speed`, `money`, `ammo`, `damage`, `cooldown`, `jump`, `skill`, `unlock`, etc.). **Treat as leads — always verify!** |
| `list_assemblies` | `(query="", limit=100, workspace="")` | Query the 175-entry `assemblies_manifest.json` (`index`, `name`, `tdStart..tdEnd`, `typeCount`, `fieldStart`, `methodStart`, `entryPoint`, `flags`, `pkt`). |

### E. v25 Semantic Intelligence (5 tools)
| Tool | Signature / Key Args | When & How to Use |
|---|---|---|
| `find_by_role` | `(role_query, limit=40, workspace="")` | Search classes tagged with semantic roles (`Combat`, `Network`, `UI`, `Player`, `Enemy`, `Inventory`, `Audio`, `Quest`, etc.) in `semantic_index.json` / `symbol_intel.json`. |
| `get_semantic_intel` | `(class_name, workspace="")` | Get all v25 intel for one class: `roles`, `aliasHints` (recovered names for obfuscated classes), `structHash`, `backingLinks`, and `ifix` patches. |
| `search_proto_messages` | `(query="", limit=50, workspace="")` | List detected Network/Protobuf message classes. |
| `search_ifix_patches` | `(query="", limit=50, workspace="")` | Search `[IFix.Core.IDTagAttribute]` hotfix-patched methods and patch IDs. |
| `find_singletons` | `(query="", limit=50, workspace="")` | List detected Singleton classes with static instance offsets / live pointers. |

### F. Raw Binary, Disassembly & Pattern Scanning (8 tools)
| Tool | Signature / Key Args | When & How to Use |
|---|---|---|
| `load_binary` | `(binary_path, name="")` | Attach raw `GameAssembly.dll` or `libil2cpp.so`. |
| `binary_info` | `(binary="")` | Show PE/ELF sections and image base (ZZZ `GameAssembly.dll` default base = `0x180000000`). |
| `resolve_addr` | `(addr, binary="")` | Normalize `VA` ⇄ `RVA` (also accepts `sub_XXXX`). |
| `hex_view` | `(addr, size=128, binary="")` | Hex + ASCII dump at RVA/VA. |
| `find_pattern` | `(pattern, limit=20, binary="")` | IDA-style AOB scan (`"48 8B 05 ? ? ? ?"`) → matching RVAs. |
| `find_text` | `(text, limit=20, binary="")` | Search ASCII + UTF-16LE strings directly in the binary. |
| `disasm` | `(addr, count=32, binary="")` | Capstone x64 disassembly starting at RVA/VA with call/jump annotations. |
| `trace_calls` | `(addr, max_insn=120, binary="")` | Walk instructions of a function and summarize direct call targets. |

### G. Project, Diff & Admin (5 tools)
| Tool | Signature / Key Args | When & How to Use |
|---|---|---|
| `project_info` | `()` | Summary of all loaded dumps, workspaces, and binaries. |
| `compare_dumps` | `(name_a, name_b, kind="types")` | Diff two loaded dumps (`kind="types"` or `"methods"`) across game updates. |
| `export_json` | `(query, kind="types", limit=200, dump="")` | Export matching types/methods/fields as JSON. |
| `recent_queries` | `(limit=15)` | Audit recent search/lookup calls in this session. |
| `server_log` | `(limit=50)` | Inspect recent DumpLab server log lines. |

---

## 4. Recommended AI Workflows

### Workflow 1: Finding & Verifying a Hook Target (Never Guess!)
1. **Scout:** Run `search` (e.g. `scopes="enum,method,field"`), `find_by_role`, or `mod_targets(domain)`.
2. **Check Enums & Surroundings:** Run `enum_values` on related enums and `near_type` (`radius=5..10`) on hit classes. Many obfuscated ZZZ gameplay classes sit adjacent in `tdIdx` to readable enums or managers!
3. **Check Image:** Confirm the returned `image` (e.g. `Assembly-CSharp.dll` vs `mscorlib.dll` vs `UnityEngine.CoreModule.dll`) or narrow searches directly with `search_methods_in_image`.
4. **Resolve Obfuscated Names:** Call `get_semantic_intel(class_name)` for `aliasHints` and `backingLinks`, and `get_type(class_name)` to inspect exact field offsets (`off: 0x..`), `static_off`, `size`, and `vtable`.
5. **Trace Call Graph:** Call `method_context(rva)` → inspect `[Context]` `Callers:`, `Calls:`, `Chains:`, `Strings:`, and `Offsets:` → walk up with `who_calls(rva)` until you find the clean, non-shared hook point.
6. **Verify Binary (if binary loaded):** Run `disasm(rva, 32)` to verify prologue/register usage and `find_pattern` on the prologue bytes to confirm AOB uniqueness.

### Workflow 2: UI Text / String → Gameplay Handler
1. `find_string_users("...")` (or `search_literals`) → get RVAs using that string.
2. `resolve_rva_batch("0x..., 0x...")` → see owning class, `image`, and signature for every hit at once.
3. `who_calls` / `method_context` → trace back to the controller/subsystem.

### Workflow 3: Cross-Update Porting
1. `load_dump` old build + `load_dump` new build → `compare_dumps(old, new)`.
2. Use `structHash` from `get_semantic_intel`, string literals (`find_string_users`), and `find_pattern` to relocate moved or renamed obfuscated functions.

---

## 5. Rules for AI Agents
- **Always cite tool output:** Include `image`, `owner`, `name`, `rva` (and `offset` / `token` / `slot`) from actual tool responses. Never invent or extrapolate offsets, enum values, or RVAs.
- **Check `image` first:** Never hook a generic `mscorlib.dll` / `System.*` helper when you meant game logic, or vice versa.
- **Unresolved `who_calls` addresses** (no `name` field) are thunks, generic instantiations, or stubs — inspect with `disasm` rather than guessing.
- **Obfuscated names** (10–11 random uppercase letters) are real metadata symbols; determine their role via `get_semantic_intel`, `near_type`, `get_type`, `method_context`, and `enum_values` — never guess by renaming them from thin air.
- **Prefer targeted queries:** Start with `limit=20..50` or `search_methods_in_image`; load `with_xrefs=False` first if you only need `[Context]` and literals quickly.
- **When IDA is still needed:** DumpLab gives 32-instruction disassembly windows and direct-call xrefs; use IDA/Ghidra when you need full-function decompiled pseudocode or indirect/virtual call targets.
