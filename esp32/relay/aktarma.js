// SPDX-License-Identifier: Apache-2.0
// Dugerior relay using a Worker and Durable Object. Only encrypted payloads pass through.
// Board    WebSocket  /kart/ID
// Client   POST       /k/ID/SESSION sends data and returns the reply. x-bitti=1 signals end. DELETE releases the session.
// Each message carries type (1 start, 0 data, 2 end), session number and payload.
// KIMLIKLER holds the comma-separated list of permitted IDs.
import { DurableObject } from "cloudflare:workers";

const BEKLE = 25_000, ESKI = 70_000, PARCA = 1000;

export default {
  fetch(istek, env) {
    const [, tur, kimlik, oturum] = new URL(istek.url).pathname.split("/");
    if (!kimlik || kimlik.length < 32 || !(env.KIMLIKLER || "").split(",").includes(kimlik)) return new Response(null, { status: 404 });
    const kart = tur === "kart" && istek.headers.get("Upgrade")?.toLowerCase() === "websocket";
    const istemci = tur === "k" && oturum && (istek.method === "POST" || istek.method === "DELETE");
    if (!kart && !istemci) return new Response(null, { status: 404 });
    return env.KART.get(env.KART.idFromName(kimlik)).fetch(istek);
  },
};

export class Kart extends DurableObject {
  oturum = null; // { id, no, gelen: [], bitti, an }
  no = Math.floor(Math.random() * 256);
  uyuyan = new Set();
  sira = new Set(); // insertion order, one ticket per waiting request

  uyandir() { for (const f of this.uyuyan) f(); this.uyuyan.clear(); }

  // Wait for the condition or timeout.
  async bekle(kosul, sure) {
    const son = Date.now() + sure;
    while (!kosul()) {
      const kalan = son - Date.now();
      if (kalan <= 0) return false;
      let t, uyan;
      await new Promise((c) => { uyan = c; this.uyuyan.add(c); t = setTimeout(c, kalan); });
      this.uyuyan.delete(uyan);
      clearTimeout(t);
    }
    return true;
  }

  kart() { return this.ctx.getWebSockets().filter((w) => w.readyState === WebSocket.OPEN).at(-1); }

  birak() { this.oturum = null; this.uyandir(); }

  async fetch(istek) {
    if (istek.headers.get("Upgrade")) {
      for (const w of this.ctx.getWebSockets()) w.close(1000, "new connection");
      this.birak();
      const [dis, ic] = Object.values(new WebSocketPair());
      this.ctx.acceptWebSocket(ic);
      return new Response(null, { status: 101, webSocket: dis });
    }
    const id = new URL(istek.url).pathname.split("/")[3];
    if (istek.method === "DELETE") {
      if (this.oturum?.id === id) {
        const o = this.oturum;
        this.birak();
        if (o.ws === this.kart()) {
          try { o.ws.send(new Uint8Array([2, o.no])); } catch { /* already closed */ }
        }
      }
      return new Response();
    }
    const govde = new Uint8Array(await istek.arrayBuffer());
    if (this.oturum?.id !== id) {
      // Serialize board sessions and discard abandoned ones.
      if (!govde.length) return new Response(null, { status: 410 });
      const siram = () => this.sira.values().next().value === istek &&
        (!this.oturum || Date.now() - this.oturum.an > ESKI);
      this.sira.add(istek);
      try {
        if (!siram() && !(await this.bekle(siram, BEKLE))) return new Response(null, { status: 429 });
        const k = this.kart();
        if (!k) return new Response(null, { status: 503 });
        this.no = (this.no + 1) % 256;
        this.oturum = { id, no: this.no, gelen: [], bitti: false, an: Date.now(), ws: k };
      } finally {
        this.sira.delete(istek);
        this.uyandir();
      }
    }
    const o = this.oturum, k = this.kart();
    o.an = Date.now();
    if (!k || o.ws !== k) { this.birak(); return new Response(null, { status: 503 }); }
    try {
      if (!o.basladi) {
        o.basladi = true;
        k.send(new Uint8Array([1, o.no]));
      }
      if (!o.bitti) for (let i = 0; i < govde.length; i += PARCA) {
        const p = govde.subarray(i, i + PARCA), b = new Uint8Array(p.length + 2);
        b[1] = o.no;
        b.set(p, 2);
        k.send(b);
        if (this.oturum !== o) return new Response(null, { status: 503 });
      }
    } catch {
      if (this.oturum === o) this.birak();
      return new Response(null, { status: 503 });
    }
    await this.bekle(() => o.gelen.length || o.bitti || this.oturum !== o, BEKLE);
    if (this.oturum !== o) return new Response(null, { status: 503 });
    const cevap = new Blob(o.gelen), bitti = o.bitti;
    o.gelen = [];
    o.an = Date.now();
    if (bitti && this.oturum === o) this.birak();
    return new Response(cevap, { headers: bitti ? { "x-bitti": "1" } : {} });
  }

  webSocketMessage(w, ileti) {
    if (typeof ileti === "string" || w !== this.kart() || !this.oturum) return;
    const b = new Uint8Array(ileti);
    if (b[1] !== this.oturum.no) return;
    if (b[0] === 2) this.oturum.bitti = true;
    else if (b[0] === 0) this.oturum.gelen.push(b.slice(2));
    this.uyandir();
  }

  webSocketClose(w, kod) {
    if (this.oturum?.ws === w) this.birak();
    if (kod !== 1006) w.close(kod);
  }

  webSocketError(w) { if (this.oturum?.ws === w) this.birak(); }
}
