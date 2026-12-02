/***************************************************************************************
 * File         : prefetcher/load_prof.cc
 * Description  : Lab4 load-PC profiler. See load_prof.h. Analysis instrumentation only:
 *                it reads op/req state, never changes it, and is off by default.
 *
 * Output (one per run, named after OUTPUT_DIR's path below "simulations/"):
 *   <tag>.loadprof.csv    one row per load PC that missed the dcache or the MLC
 *   <tag>.loadaddr.csv    first LOAD_PROF_SAMPLE addresses of the top PCs
 ***************************************************************************************/

#include "prefetcher/load_prof.h"

extern "C" {
#include "globals/assert.h"
#include "globals/global_defs.h"
#include "globals/global_types.h"
#include "globals/global_vars.h"
#include "globals/utils.h"

#include "core.param.h"
#include "general.param.h"
#include "isa/isa_macros.h"
#include "memory/mem_req.h"
#include "op.h"
#include "prefetcher/pref.param.h"
}

#include <algorithm>
#include <cstdio>
#include <climits>
#include <cstdlib>
#include <cstring>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace {

constexpr size_t kMaxDeltas = 1024;   // distinct deltas tracked per PC; the rest go to "other"
constexpr size_t kMaxProducers = 64;  // distinct producer PCs tracked per PC
constexpr int kTaintWidth = 2;        // producer load PCs kept per register

struct PcProf {
  uint64_t acc = 0;           // retired on-path accesses
  uint64_t dc_miss = 0;       // of which missed the dcache
  uint64_t mlc_miss_op = 0;   // waited on a request that missed the MLC
  uint64_t llc_miss_op = 0;   // waited on a request that missed the LLC
  uint64_t mlc_miss_req = 0;  // MLC demand-load misses attributed to this PC (per request)
  uint64_t last_va = 0;
  bool has_last = false;
  uint64_t n_delta = 0;
  uint64_t delta_other = 0;
  std::unordered_map<int64_t, uint64_t> deltas;
  uint64_t line_changes = 0;  // consecutive accesses that changed line
  uint64_t line_next = 0;     // ... by exactly +1 line
  std::unordered_set<uint64_t> uniq;
  uint64_t n_with_prod = 0;  // instances whose address came from a load
  uint64_t prod_other = 0;
  std::unordered_map<uint64_t, uint64_t> prods;
  std::vector<uint64_t> sample;
};

struct CoreProf {
  std::unordered_map<uint64_t, PcProf> pcs;
  uint64_t taint[NUM_REG_IDS][kTaintWidth] = {};
};

std::vector<CoreProf>* g_prof = nullptr;

bool recording(uns proc_id) {
  if (!LOAD_PROF_ON)
    return false;
  if (FULL_WARMUP && !warmup_dump_done[proc_id])
    return false;
  if (!g_prof)
    g_prof = new std::vector<CoreProf>(NUM_CORES);
  return true;
}

void taint_merge(uint64_t dst[kTaintWidth], const uint64_t src[kTaintWidth]) {
  for (int i = 0; i < kTaintWidth; i++) {
    uint64_t p = src[i];
    if (!p)
      continue;
    bool dup = false;
    int free_slot = -1;
    for (int j = 0; j < kTaintWidth; j++) {
      if (dst[j] == p)
        dup = true;
      if (!dst[j] && free_slot < 0)
        free_slot = j;
    }
    if (!dup && free_slot >= 0)
      dst[free_slot] = p;
  }
}

std::string out_tag() {
  std::string dir = OUTPUT_DIR ? OUTPUT_DIR : ".";
  char resolved[PATH_MAX];
  if (realpath(dir.c_str(), resolved))
    dir = resolved;
  size_t pos = dir.find("simulations/");
  std::string tag = pos == std::string::npos ? dir : dir.substr(pos + strlen("simulations/"));
  while (!tag.empty() && tag.back() == '/')
    tag.pop_back();
  for (char& c : tag)
    if (c == '/')
      c = '.';
  if (tag.empty() || tag == ".")
    tag = "run";
  return tag;
}

}  // namespace

extern "C" {

void load_prof_fill(Op* op, Mem_Req* req) {
  if (!LOAD_PROF_ON)
    return;
  op->engine_info.an_filled = TRUE;
  op->engine_info.an_mlc_miss = req->mlc_miss;
  op->engine_info.an_llc_miss = req->l1_miss;
}

void load_prof_mlc_req_miss(uns8 proc_id, Addr pc) {
  if (!recording(proc_id) || !pc)
    return;
  (*g_prof)[proc_id].pcs[pc].mlc_miss_req++;
}

void load_prof_retire(Op* op) {
  if (!recording(op->proc_id))
    return;
  CoreProf& cp = (*g_prof)[op->proc_id];
  const Static_Op_Info* u = op->uop;

  // taint carried by the source registers (for a load: its address registers)
  uint64_t src_taint[kTaintWidth] = {};
  for (uns i = 0; i < u->num_src_regs; i++) {
    uns id = u->srcs[i].id;
    if (id < NUM_REG_IDS)
      taint_merge(src_taint, cp.taint[id]);
  }

  const bool is_load = u->mem_type == MEM_LD;
  if (is_load) {
    const uint64_t pc = op->inst->addr;
    const uint64_t va = op->oracle_info.va;
    PcProf& p = cp.pcs[pc];
    p.acc++;
    if (op->oracle_info.dcmiss) {
      p.dc_miss++;
      if (op->engine_info.an_filled) {
        p.mlc_miss_op += op->engine_info.an_mlc_miss ? 1 : 0;
        p.llc_miss_op += op->engine_info.an_llc_miss ? 1 : 0;
      }
    }
    if (p.has_last) {
      int64_t d = (int64_t)(va - p.last_va);
      p.n_delta++;
      auto it = p.deltas.find(d);
      if (it != p.deltas.end())
        it->second++;
      else if (p.deltas.size() < kMaxDeltas)
        p.deltas.emplace(d, 1);
      else
        p.delta_other++;
      int64_t ld = (int64_t)((va >> 6) - (p.last_va >> 6));
      if (ld != 0) {
        p.line_changes++;
        if (ld == 1)
          p.line_next++;
      }
    }
    p.last_va = va;
    p.has_last = true;
    p.uniq.insert(va);
    if (p.sample.size() < LOAD_PROF_SAMPLE)
      p.sample.push_back(va);

    bool any = false;
    for (int i = 0; i < kTaintWidth; i++) {
      uint64_t prod = src_taint[i];
      if (!prod)
        continue;
      any = true;
      auto it = p.prods.find(prod);
      if (it != p.prods.end())
        it->second++;
      else if (p.prods.size() < kMaxProducers)
        p.prods.emplace(prod, 1);
      else
        p.prod_other++;
    }
    if (any)
      p.n_with_prod++;
  }

  // destination taint: a load produces its own PC, anything else forwards its sources
  for (uns i = 0; i < u->num_dest_regs; i++) {
    uns id = u->dests[i].id;
    if (id >= NUM_REG_IDS)
      continue;
    if (is_load) {
      cp.taint[id][0] = op->inst->addr;
      for (int j = 1; j < kTaintWidth; j++)
        cp.taint[id][j] = 0;
    } else {
      for (int j = 0; j < kTaintWidth; j++)
        cp.taint[id][j] = src_taint[j];
    }
  }
}

void load_prof_done(void) {
  if (!LOAD_PROF_ON || !g_prof)
    return;
  std::string dir = (LOAD_PROF_DIR && LOAD_PROF_DIR[0]) ? LOAD_PROF_DIR : (OUTPUT_DIR ? OUTPUT_DIR : ".");
  std::string tag = out_tag();
  for (uns proc = 0; proc < NUM_CORES; proc++) {
    CoreProf& cp = (*g_prof)[proc];
    std::string suffix = NUM_CORES > 1 ? (".core" + std::to_string(proc)) : "";
    std::string fn = dir + "/" + tag + suffix + ".loadprof.csv";
    FILE* f = fopen(fn.c_str(), "w");
    if (!f) {
      fprintf(stderr, "load_prof: cannot open %s\n", fn.c_str());
      continue;
    }
    fprintf(f,
            "pc,acc,dc_miss,mlc_miss_req,mlc_miss_op,llc_miss_op,uniq_addr,uniq_line,n_delta,zero_delta,"
            "delta64,d1,c1,d2,c2,d3,c3,delta_other,line_changes,line_next,n_with_prod,"
            "p1,p1c,p2,p2c,p3,p3c,self_prod\n");
    std::vector<std::pair<uint64_t, PcProf*>> rows;
    for (auto& kv : cp.pcs)
      if (kv.second.dc_miss || kv.second.mlc_miss_req)
        rows.emplace_back(kv.first, &kv.second);
    std::sort(rows.begin(), rows.end(), [](const auto& a, const auto& b) { return a.second->dc_miss > b.second->dc_miss; });

    for (auto& r : rows) {
      PcProf& p = *r.second;
      std::unordered_set<uint64_t> lines;
      for (uint64_t a : p.uniq)
        lines.insert(a >> 6);
      std::vector<std::pair<int64_t, uint64_t>> ds;
      uint64_t zero = 0, d64 = 0;
      for (auto& kv : p.deltas) {
        if (kv.first == 0)
          zero = kv.second;
        else
          ds.emplace_back(kv.first, kv.second);
        if (kv.first == 64)
          d64 = kv.second;
      }
      std::sort(ds.begin(), ds.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
      std::vector<std::pair<uint64_t, uint64_t>> ps(p.prods.begin(), p.prods.end());
      std::sort(ps.begin(), ps.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
      uint64_t self = p.prods.count(r.first) ? p.prods[r.first] : 0;
      fprintf(f, "0x%llx,%llu,%llu,%llu,%llu,%llu,%zu,%zu,%llu,%llu,%llu", (unsigned long long)r.first,
              (unsigned long long)p.acc, (unsigned long long)p.dc_miss, (unsigned long long)p.mlc_miss_req,
              (unsigned long long)p.mlc_miss_op, (unsigned long long)p.llc_miss_op, p.uniq.size(), lines.size(),
              (unsigned long long)p.n_delta, (unsigned long long)zero, (unsigned long long)d64);
      for (size_t i = 0; i < 3; i++) {
        if (i < ds.size())
          fprintf(f, ",%lld,%llu", (long long)ds[i].first, (unsigned long long)ds[i].second);
        else
          fprintf(f, ",,0");
      }
      fprintf(f, ",%llu,%llu,%llu,%llu", (unsigned long long)p.delta_other, (unsigned long long)p.line_changes,
              (unsigned long long)p.line_next, (unsigned long long)p.n_with_prod);
      for (size_t i = 0; i < 3; i++) {
        if (i < ps.size())
          fprintf(f, ",0x%llx,%llu", (unsigned long long)ps[i].first, (unsigned long long)ps[i].second);
        else
          fprintf(f, ",,0");
      }
      fprintf(f, ",%llu\n", (unsigned long long)self);
    }
    fclose(f);

    // address samples for the top PCs by dcache misses and by MLC misses (union)
    std::unordered_set<uint64_t> top;
    for (size_t i = 0; i < rows.size() && i < 20; i++)
      top.insert(rows[i].first);
    std::sort(rows.begin(), rows.end(),
              [](const auto& a, const auto& b) { return a.second->mlc_miss_req > b.second->mlc_miss_req; });
    for (size_t i = 0; i < rows.size() && i < 20; i++)
      top.insert(rows[i].first);
    std::string fa = dir + "/" + tag + suffix + ".loadaddr.csv";
    FILE* g = fopen(fa.c_str(), "w");
    if (g) {
      fprintf(g, "pc,idx,va\n");
      for (uint64_t pc : top) {
        PcProf& p = cp.pcs[pc];
        for (size_t i = 0; i < p.sample.size(); i++)
          fprintf(g, "0x%llx,%zu,0x%llx\n", (unsigned long long)pc, i, (unsigned long long)p.sample[i]);
      }
      fclose(g);
    }
  }
}

}  // extern "C"
