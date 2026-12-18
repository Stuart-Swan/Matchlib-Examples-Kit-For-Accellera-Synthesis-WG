#pragma once
#include "../rules_common/sim.h"

// Testbench only. Build the Q.CT.InputStagingResidue graph from completed
// occurrences. Never infer a required edge from print order or timestamps.
enum Step { Admit, Capture, Move, Retire };
struct History {
  static const int words = 6, size = 4*words;
  int count[4] = {};
  int time[size] = {};
  static int id(Step s, int i) { return 4*i+s; }

  void record(Step s, int value, int t) {
    if (value < 0) return;
    check(count[s]<words && value==count[s], "lost, duplicated or reordered word");
    if (count[s]<words) time[id(s,count[s]++)] = t;
  }

  struct Graph {
    bool path[size][size] = {};
    void close() {
      for (int k=0; k<size; ++k)
        for (int i=0; i<size; ++i)
          if (path[i][k])
            for (int j=0; j<size; ++j) path[i][j] |= path[k][j];
    }
  };

  void verify_prefix() const {
    Graph g, fifo;
    auto add = [&](Graph& graph, int from, int to, bool allow_tie) {
      if (!time[to]) return;
      check(time[from] && (time[from]<time[to] || (allow_tie && time[from]==time[to])),
            "missing predecessor or illegal same-edge dependency");
      graph.path[from][to] = true;
    };
    for (int i=0; i<words; ++i) {
      const int a=id(Admit,i), c=id(Capture,i), m=id(Move,i), r=id(Retire,i);
      add(g,a,c,false); add(g,c,m,false); add(g,m,r,false);
      if (i) {
        for (Step s : {Admit,Capture,Move,Retire}) add(g,id(s,i-1),id(s,i),false);
        add(g,id(Move,i-1),c,true);   // Old a leaves before its replacement.
        add(g,id(Retire,i-1),m,true);   // Old b leaves before its replacement.
      }
      if (i>=2) add(g,id(Capture,i-2),a,false);

      // Independent comparison graph for an outer FIFO of capacity 2+2.
      add(fifo,a,r,false);
      if (i) {
        add(fifo,id(Admit,i-1),a,false);
        add(fifo,id(Retire,i-1),r,false);
      }
      if (i>=4) add(fifo,id(Retire,i-4),a,false);
    }
    g.close();
    fifo.close();
    // Project only AFTER closure, retaining paths through hidden moves.
    for (int i=0; i<size; ++i) {
      check(!g.path[i][i], "cycle in staging order");
      if (i%4!=Admit && i%4!=Retire) continue;
      for (int j=0; j<size; ++j)
        if (j%4==Admit || j%4==Retire)
          check(g.path[i][j]==fifo.path[i][j], "outer order differs from FIFO order");
    }
    if (count[Admit]>=5 && count[Retire]>=1) {
      const int r=id(Retire,0), a=id(Admit,3);
      check(!g.path[r][a] && !g.path[a][r], "spurious order between R0 and A3");
      check(g.path[r][id(Admit,4)], "missing R0 to A4 capacity path");
    }
  }

  void finish(bool paused) const {
    for (int n : count) check(n==words, "incomplete transfer inventory");
    for (int i=0; i<words; ++i) {
      const int delay = paused ? 2 : 0;
      check(time[id(Admit,i)] == i+1+(i>=4 ? delay : 0), "wrong admission cycle");
      check(time[id(Capture,i)] == i+2+(i>=2 ? delay : 0), "wrong capture cycle");
      check(time[id(Move,i)] == i+3+(i>=1 ? delay : 0), "wrong move cycle");
      check(time[id(Retire,i)] == i+4+delay, "wrong retirement cycle");
    }
  }
};
