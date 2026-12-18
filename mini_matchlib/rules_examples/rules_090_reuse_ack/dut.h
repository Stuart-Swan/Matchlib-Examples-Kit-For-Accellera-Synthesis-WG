#pragma once
#include "../rules_common/edge_fifo.h"

enum release_policy { on_return, timed, acknowledged };

// A request identifies a resource that the worker still needs. A second
// owner can start reusing it when the reuse message transfers.
struct issuer : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_out<word_t> SC_NAMED(request), SC_NAMED(reuse);
  msg_in<word_t> SC_NAMED(reply);
  sc_signal<bool> SC_NAMED(sent), SC_NAMED(confirmed);
  const release_policy policy;

  SC_HAS_PROCESS(issuer);
  issuer(sc_module_name name,release_policy how) : sc_module(name),policy(how) {
    SC_THREAD(run); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void run() {
    request.reset_push(); reuse.reset_push(); reply.reset_pop();
    sent=false; confirmed=false;
    wait(); wait();
    const word_t tag=0x31;
    request.push(tag);
    sent=true;                              // Library call has returned.
    if (policy==timed) wait(4);
    if (policy!=acknowledged) reuse.push(tag);
    const word_t response=reply.pop();       // Drain the same reply in all trials.
    confirmed=response==tag;
    if (policy==acknowledged && response==tag) reuse.push(tag);
  }
};

struct worker : sc_module {
  sc_in<bool> SC_NAMED(clk), SC_NAMED(rst_bar);
  msg_in<word_t> SC_NAMED(job);
  msg_out<word_t> SC_NAMED(ack);
  sc_signal<bool> SC_NAMED(accepted), SC_NAMED(finished);
  const bool slow;

  SC_HAS_PROCESS(worker);
  worker(sc_module_name name,bool delay) : sc_module(name),slow(delay) {
    SC_THREAD(run); sensitive << clk.pos(); reset_signal_is(rst_bar,false);
  }

  void run() {
    job.reset_pop(); ack.reset_push();
    accepted=false; finished=false;
    wait();
    if (slow) wait(6);
    const word_t id=job.pop();
    accepted=true;
    wait(2);                                // Last use of the resource.
    finished=true;
    ack.push(id);
  }
};
