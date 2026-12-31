"use strict";
var __defProp = Object.defineProperty;
var __getOwnPropDesc = Object.getOwnPropertyDescriptor;
var __getOwnPropNames = Object.getOwnPropertyNames;
var __hasOwnProp = Object.prototype.hasOwnProperty;
var __defNormalProp = (obj, key, value) => key in obj ? __defProp(obj, key, { enumerable: true, configurable: true, writable: true, value }) : obj[key] = value;
var __esm = (fn, res, err) => function __init() {
  if (err) throw err[0];
  try {
    return fn && (res = (0, fn[__getOwnPropNames(fn)[0]])(fn = 0)), res;
  } catch (e) {
    throw err = [e], e;
  }
};
var __export = (target, all) => {
  for (var name in all)
    __defProp(target, name, { get: all[name], enumerable: true });
};
var __copyProps = (to, from, except, desc) => {
  if (from && typeof from === "object" || typeof from === "function") {
    for (let key of __getOwnPropNames(from))
      if (!__hasOwnProp.call(to, key) && key !== except)
        __defProp(to, key, { get: () => from[key], enumerable: !(desc = __getOwnPropDesc(from, key)) || desc.enumerable });
  }
  return to;
};
var __toCommonJS = (mod2) => __copyProps(__defProp({}, "__esModule", { value: true }), mod2);
var __publicField = (obj, key, value) => __defNormalProp(obj, typeof key !== "symbol" ? key + "" : key, value);

// ../dl/node_modules/@noble/hashes/_u64.js
function setU64FromNum(view, byteOffset, n, isLE3) {
  const h = fromNumH(n);
  const l = fromNumL(n);
  view.setUint32(byteOffset, isLE3 ? l : h, isLE3);
  view.setUint32(byteOffset + 4, isLE3 ? h : l, isLE3);
}
var fromNumH, fromNumL;
var init_u64 = __esm({
  "../dl/node_modules/@noble/hashes/_u64.js"() {
    fromNumH = (n) => n / 2 ** 32 | 0;
    fromNumL = (n) => n >>> 0;
  }
});

// ../dl/node_modules/@noble/hashes/utils.js
function isBytes(a) {
  return a instanceof Uint8Array || ArrayBuffer.isView(a) && a.constructor.name === "Uint8Array" && "BYTES_PER_ELEMENT" in a && a.BYTES_PER_ELEMENT === 1;
}
function anumber(n, title = "") {
  if (typeof n !== "number")
    throw new TypeError(atitle(title) + "expected number, got " + typeof n);
  if (!Number.isSafeInteger(n) || n < 0)
    throw new RangeError(atitle(title) + "expected integer >= 0, got " + n);
  return n;
}
function _checkOutputLength(length, title = "outputLen") {
  anumber(length, title);
  if (length >= 2 ** 29)
    throw new RangeError(atitle(title) + "expected fewer than 2^29 bytes");
  return length;
}
function abool(value, title = "") {
  if (typeof value !== "boolean")
    throw new TypeError(atitle(title) + "expected boolean, got type=" + typeof value);
  return value;
}
function abytes(value, length, title = "") {
  if (isBytes(value) && (length === void 0 || value.length === length))
    return value;
  if (length !== void 0)
    anumber(length, "length");
  const bytes = isBytes(value);
  const ofLen = length !== void 0 ? ` of length ${length}` : "";
  const got = bytes ? `length=${value.length}` : `type=${typeof value}`;
  const message = atitle(title) + "expected Uint8Array" + ofLen + ", got " + got;
  if (!bytes)
    throw new TypeError(message);
  throw new RangeError(message);
}
function copyBytes(bytes) {
  return Uint8Array.from(abytes(bytes));
}
function ahash(h) {
  if (typeof h !== "function" || typeof h.create !== "function")
    throw new TypeError("expected hash wrapped by utils.createHasher");
  if (Object.prototype.hasOwnProperty.call(h, "tupleMode") && h.tupleMode)
    throw new TypeError("expected a byte-stream hash");
  anumber(h.outputLen);
  anumber(h.blockLen);
  if (h.outputLen < 1 || h.blockLen < 1)
    throw new Error("hash blockLen / outputLen must be >= 1");
}
function aexists(instance, checkFinished = true) {
  if (checkFinished !== true && checkFinished !== false)
    throw new TypeError('"checkFinished" expected boolean, got type=' + typeof checkFinished);
  if (instance.destroyed)
    throw new Error("hash was destroyed");
  if (checkFinished && instance.finished)
    throw new Error("digest() was already called");
}
function aoutput(out, instance) {
  abytes(out, void 0, "output");
  const min = instance.outputLen;
  if (!(out.length >= min)) {
    throw new RangeError('"output" expected length >= ' + min);
  }
}
function u32(arr) {
  return new Uint32Array(arr.buffer, arr.byteOffset, Math.floor(arr.byteLength / 4));
}
function clean(...arrays) {
  for (let i = 0; i < arrays.length; i++) {
    arrays[i].fill(0);
  }
}
function createView(arr) {
  return new DataView(arr.buffer, arr.byteOffset, arr.byteLength);
}
function rotr(word, shift) {
  return word << 32 - shift | word >>> shift;
}
function byteSwap(word) {
  return word << 24 & 4278190080 | word << 8 & 16711680 | word >>> 8 & 65280 | word >>> 24 & 255;
}
function byteSwap32(arr) {
  for (let i = 0; i < arr.length; i++) {
    arr[i] = byteSwap(arr[i]);
  }
  return arr;
}
function bytesToHex(bytes) {
  abytes(bytes);
  if (hasHexBuiltin)
    return bytes.toHex();
  const batch = [];
  let hex = "";
  for (const byte of bytes) {
    batch.push(hexes[byte]);
    if (batch.length === 4096) {
      hex += batch.join("");
      batch.length = 0;
    }
  }
  return hex + batch.join("");
}
function asciiToBase16(ch) {
  return ch >= 48 && ch <= 57 ? ch - 48 : ch >= 65 && ch <= 70 ? ch - (65 - 10) : ch >= 97 && ch <= 102 ? ch - (97 - 10) : void 0;
}
function hexToBytes(hex) {
  if (typeof hex !== "string")
    throw new TypeError("hex string expected, got " + typeof hex);
  if (hasHexBuiltin) {
    try {
      return Uint8Array.fromHex(hex);
    } catch (error) {
      if (error instanceof SyntaxError)
        throw new RangeError(error.message);
      throw error;
    }
  }
  const hl = hex.length;
  const al = hl / 2;
  if (hl % 2)
    throw new RangeError("hex string expected, got unpadded hex of length " + hl);
  const array = new Uint8Array(al);
  for (let ai = 0, hi = 0; ai < al; ai++, hi += 2) {
    const n1 = asciiToBase16(hex.charCodeAt(hi));
    const n2 = asciiToBase16(hex.charCodeAt(hi + 1));
    if (n1 === void 0 || n2 === void 0) {
      const char = hex[hi] + hex[hi + 1];
      throw new RangeError('hex string expected, got non-hex character "' + char + '" at index ' + hi);
    }
    array[ai] = n1 * 16 + n2;
  }
  return array;
}
function utf8ToBytes(str) {
  if (typeof str !== "string")
    throw new TypeError("string expected");
  const encoded = new TextEncoder().encode(str);
  try {
    return new Uint8Array(encoded);
  } finally {
    clean(encoded);
  }
}
function concatBytes(...arrays) {
  let sum = 0;
  for (let i = 0; i < arrays.length; i++) {
    const a = arrays[i];
    abytes(a);
    sum += a.length;
  }
  const res = new Uint8Array(sum);
  for (let i = 0, pad = 0; i < arrays.length; i++) {
    const a = arrays[i];
    res.set(a, pad);
    pad += a.length;
  }
  return res;
}
function checkOpts(defaults, opts, title = "opts", keys = []) {
  aopts(defaults, "defaults");
  if (opts !== void 0)
    aopts(opts, title);
  const merged = Object.assign(/* @__PURE__ */ Object.create(null), defaults, opts);
  if (opts === void 0)
    return merged;
  const proto = Object.getPrototypeOf(opts);
  if ((proto === Object.prototype || proto === null) && Object.getOwnPropertyNames(opts).length === Object.keys(opts).length)
    return merged;
  for (const k of keys.concat(Object.keys(defaults))) {
    if (hasOwn(opts, k)) {
      if (!Object.prototype.propertyIsEnumerable.call(opts, k))
        merged[k] = opts[k];
    } else if (k in opts) {
      for (let p = proto; p !== null; p = Object.getPrototypeOf(p)) {
        if (!hasOwn(p, k))
          continue;
        if (p === Object.prototype)
          break;
        throw new TypeError(`"${k}" option must be an own property`);
      }
    }
  }
  return merged;
}
function _hashOnce(hash, message) {
  try {
    _checkOutputLength(hash.outputLen);
    return hash.update(message).digest();
  } catch (error) {
    hash.destroy();
    throw error;
  }
}
function _digestOutput(hash) {
  let out;
  try {
    out = new Uint8Array(_checkOutputLength(hash.outputLen));
    hash.digestInto(out);
    return out;
  } catch (error) {
    if (out)
      clean(out);
    hash.destroy();
    throw error;
  }
}
function _wrapShortHash(stateful, maxLen, direct, onlyDefaultOpts = false) {
  const U8_PROTOTYPE = Uint8Array.prototype;
  const GET_PROTOTYPE = Object.getPrototypeOf;
  const IS_VIEW = ArrayBuffer.isView;
  const HAS_OWN = Object.prototype.hasOwnProperty;
  const GET_TAG = Object.getOwnPropertyDescriptor(GET_PROTOTYPE(U8_PROTOTYPE), Symbol.toStringTag).get;
  const oneShot = (msg, opts) => (
    // These intrinsic checks cannot invoke input-controlled code: Proxies fail isView before
    // getPrototypeOf, while subclasses, Buffer, cross-realm views, and forged metadata stay on the
    // stateful path. Passing all checks guarantees a plain Uint8Array, so abytes(msg) is skipped.
    onlyDefaultOpts && opts !== void 0 || !IS_VIEW(msg) || GET_PROTOTYPE(msg) !== U8_PROTOTYPE || GET_TAG.call(msg) !== "Uint8Array" || HAS_OWN.call(msg, "length") || HAS_OWN.call(msg, "buffer") || HAS_OWN.call(msg, "byteOffset") || HAS_OWN.call(msg, "byteLength") || msg.length > maxLen ? stateful(msg, opts) : direct(msg, msg.length)
  );
  return Object.freeze(Object.assign(oneShot, stateful));
}
function _initHasher(hashC, hashCons, info) {
  const tmp = hashCons(void 0);
  hashC.outputLen = tmp.outputLen;
  hashC.blockLen = tmp.blockLen;
  hashC.canXOF = tmp.canXOF;
  hashC.create = (opts) => hashCons(opts);
  if (info)
    Object.assign(hashC, info);
  return Object.freeze(hashC);
}
function _createHasher(hashCons, info) {
  const hashC = (msg, opts) => {
    const h = hashCons(opts);
    try {
      return h.update(msg).digest();
    } catch (error) {
      h.destroy();
      throw error;
    }
  };
  return _initHasher(hashC, hashCons, info);
}
function randomBytes(bytesLength = 32) {
  anumber(bytesLength, "bytesLength");
  const cr = typeof globalThis === "object" ? globalThis.crypto : null;
  if (typeof cr?.getRandomValues !== "function")
    throw new Error("crypto.getRandomValues must be defined");
  if (bytesLength > 65536)
    throw new RangeError(`"bytesLength" expected <= 65536, got ${bytesLength}`);
  return cr.getRandomValues(new Uint8Array(bytesLength));
}
var atitle, hasOwn, aobject, aopts, isLE, swap8IfBE, swap32IfBE, hasHexBuiltin, hexes, oidNist;
var init_utils = __esm({
  "../dl/node_modules/@noble/hashes/utils.js"() {
    atitle = (title) => title ? `"${title}" ` : "";
    hasOwn = (o, k) => Object.prototype.hasOwnProperty.call(o, k);
    aobject = (value, label) => {
      if (value === null || typeof value !== "object" || Array.isArray(value) || Object.prototype.toString.call(value) !== "[object Object]")
        throw new TypeError(atitle(label === "object" ? "" : label) + "expected object, got type=" + typeof value);
    };
    aopts = (value, label) => {
      aobject(value, label);
      if (ArrayBuffer.isView(value))
        throw new TypeError(`"${label}" expected object, got ArrayBuffer view`);
      if (hasOwn(value, "__proto__"))
        throw new TypeError(`"${label}.__proto__" is not allowed`);
    };
    isLE = /* @__PURE__ */ (() => new Uint8Array(new Uint32Array([287454020]).buffer)[0] === 68)();
    swap8IfBE = isLE ? (n) => n : (n) => byteSwap(n) >>> 0;
    swap32IfBE = isLE ? (u) => u : byteSwap32;
    hasHexBuiltin = /* @__PURE__ */ (() => (
      // @ts-ignore
      typeof Uint8Array.from([]).toHex === "function" && typeof Uint8Array.fromHex === "function"
    ))();
    hexes = /* @__PURE__ */ Array.from({ length: 256 }, (_, i) => i.toString(16).padStart(2, "0"));
    oidNist = (suffix) => ({
      // Current NIST hashAlgs suffixes used here fit in one DER subidentifier octet.
      // Larger suffix values would need base-128 OID encoding and a different length byte.
      oid: Uint8Array.from([6, 9, 96, 134, 72, 1, 101, 3, 4, 2, suffix])
    });
  }
});

// ../dl/node_modules/@noble/hashes/_md.js
function _primeRoots(out, fn, check) {
  let h = 0;
  for (let p = 2, i = 0; i < out.length; p++) {
    let d = 2;
    while (p % d)
      d++;
    if (d === p) {
      const w = fn(p) % 1 * 2 ** 32 | 0;
      out[i++] = w;
      h = (h << 5) - h + w | 0;
    }
  }
  if (h !== check)
    throw new Error("invalid SHA2 constants");
  return out;
}
var HashMD, SHA256_IV, SHA512_IV;
var init_md = __esm({
  "../dl/node_modules/@noble/hashes/_md.js"() {
    init_u64();
    init_utils();
    HashMD = class {
      constructor(blockLen, outputLen, padOffset, isLE3) {
        __publicField(this, "blockLen");
        __publicField(this, "outputLen");
        __publicField(this, "canXOF", false);
        __publicField(this, "padOffset");
        __publicField(this, "isLE");
        // For partial updates less than block size
        __publicField(this, "buffer");
        __publicField(this, "view");
        __publicField(this, "finished", false);
        __publicField(this, "length", 0);
        __publicField(this, "pos", 0);
        __publicField(this, "destroyed", false);
        anumber(blockLen, "blockLen");
        anumber(outputLen, "outputLen");
        anumber(padOffset, "padOffset");
        abool(isLE3, "isLE");
        this.blockLen = blockLen;
        this.outputLen = outputLen;
        this.padOffset = padOffset;
        this.isLE = isLE3;
        this.buffer = new Uint8Array(blockLen);
        this.view = createView(this.buffer);
      }
      update(data) {
        aexists(this);
        abytes(data);
        const { view, buffer, blockLen } = this;
        const len = data.length;
        let processed = false;
        for (let pos = 0; pos < len; ) {
          const take = Math.min(blockLen - this.pos, len - pos);
          if (take === blockLen) {
            if (len - pos < 2 * blockLen && data.byteLength - pos >= blockLen) {
              buffer.set(len === blockLen ? data : data.subarray(pos, pos + blockLen));
              this.process(view, 0);
              buffer.fill(0);
              pos += blockLen;
              processed = true;
              continue;
            }
            const dataView = createView(data);
            for (; blockLen <= len - pos; pos += blockLen)
              this.process(dataView, pos);
            processed = true;
            continue;
          }
          buffer.set(pos === 0 && take === len ? data : data.subarray(pos, pos + take), this.pos);
          this.pos += take;
          pos += take;
          if (this.pos === blockLen) {
            this.process(view, 0);
            this.pos = 0;
            processed = true;
          }
        }
        this.length += data.length;
        if (processed)
          this.roundClean();
        return this;
      }
      digestInto(out) {
        aexists(this);
        aoutput(out, this);
        this.finished = true;
        const { buffer, view, blockLen, isLE: isLE3 } = this;
        let { pos } = this;
        buffer[pos++] = 128;
        buffer.fill(0, pos);
        if (this.padOffset > blockLen - pos) {
          this.process(view, 0);
          buffer.fill(0);
        }
        setU64FromNum(view, blockLen - 8, this.length * 8, isLE3);
        this.process(view, 0);
        this.roundClean();
        const len = this.outputLen;
        const outLen = len / 4;
        const state = this.get();
        if (len % 4 || outLen > state.length)
          throw new Error("invalid outputLen");
        for (let i = 0, p = 0; i < outLen; i++, p += 4) {
          const w = state[i];
          if (isLE3) {
            out[p] = w;
            out[p + 1] = w >>> 8;
            out[p + 2] = w >>> 16;
            out[p + 3] = w >>> 24;
          } else {
            out[p] = w >>> 24;
            out[p + 1] = w >>> 16;
            out[p + 2] = w >>> 8;
            out[p + 3] = w;
          }
        }
      }
      digest() {
        const { buffer, outputLen } = this;
        this.digestInto(buffer);
        const res = buffer.slice(0, outputLen);
        this.destroy();
        return res;
      }
      _cloneIntoMeta(to) {
        const { buffer, length, finished, destroyed, pos } = this;
        to.destroyed = destroyed;
        to.finished = finished;
        to.length = length;
        to.pos = pos;
        if (pos)
          to.buffer.set(buffer);
        return to;
      }
      clone() {
        return this._cloneInto();
      }
    };
    SHA256_IV = /* @__PURE__ */ _primeRoots(
      /* @__PURE__ */ new Uint32Array(8),
      Math.sqrt,
      -1516613119
    );
    SHA512_IV = /* @__PURE__ */ Uint32Array.from([
      1779033703,
      4089235720,
      3144134277,
      2227873595,
      1013904242,
      4271175723,
      2773480762,
      1595750129,
      1359893119,
      2917565137,
      2600822924,
      725511199,
      528734635,
      4215389547,
      1541459225,
      327033209
    ]);
  }
});

// ../dl/node_modules/@noble/hashes/sha2.js
function setBig32(out, pos, word) {
  out[pos] = word >>> 24;
  out[pos + 1] = word >>> 16;
  out[pos + 2] = word >>> 8;
  out[pos + 3] = word;
}
function sha512Compress(S, Wh, Wl) {
  let Ah = S[0] | 0;
  let Al = S[1] | 0;
  let Bh = S[2] | 0;
  let Bl = S[3] | 0;
  let Ch = S[4] | 0;
  let Cl = S[5] | 0;
  let Dh = S[6] | 0;
  let Dl = S[7] | 0;
  let Eh = S[8] | 0;
  let El = S[9] | 0;
  let Fh = S[10] | 0;
  let Fl = S[11] | 0;
  let Gh = S[12] | 0;
  let Gl = S[13] | 0;
  let Hh = S[14] | 0;
  let Hl = S[15] | 0;
  for (let i = 0; i < 80; i++) {
    const j = i & 15;
    if (i >= 16) {
      const xh = Wh[j + 1 & 15];
      const xl = Wl[j + 1 & 15];
      const yh = Wh[j + 14 & 15];
      const yl = Wl[j + 14 & 15];
      const s0h = xh >>> 1 ^ xl << 31 ^ xh >>> 8 ^ xl << 24 ^ xh >>> 7;
      const s0l = xh << 31 ^ xl >>> 1 ^ xh << 24 ^ xl >>> 8 ^ xh << 25 ^ xl >>> 7;
      const s1h = yh >>> 19 ^ yl << 13 ^ yh << 3 ^ yl >>> 29 ^ yh >>> 6;
      const s1l = yh << 13 ^ yl >>> 19 ^ yh >>> 29 ^ yl << 3 ^ yh << 26 ^ yl >>> 6;
      const lo = Wl[j + 9 & 15] + Wl[j] + (s0l >>> 0) + (s1l >>> 0);
      Wh[j] = Wh[j + 9 & 15] + Wh[j] + s0h + s1h + (lo / 2 ** 32 | 0);
      Wl[j] = lo;
    }
    const S1h = Eh >>> 14 ^ El << 18 ^ Eh >>> 18 ^ El << 14 ^ Eh << 23 ^ El >>> 9;
    const S1l = Eh << 18 ^ El >>> 14 ^ Eh << 14 ^ El >>> 18 ^ Eh >>> 9 ^ El << 23;
    const t1l = (Hl >>> 0) + SHA512_K[2 * i + 1] + Wl[j] + ((Gl ^ El & (Fl ^ Gl)) >>> 0) + (S1l >>> 0);
    const T1h = Hh + SHA512_K[2 * i] + Wh[j] + (Gh ^ Eh & (Fh ^ Gh)) + S1h;
    const S0h = Ah >>> 28 ^ Al << 4 ^ Ah << 30 ^ Al >>> 2 ^ Ah << 25 ^ Al >>> 7;
    const S0l = Ah << 4 ^ Al >>> 28 ^ Ah >>> 2 ^ Al << 30 ^ Ah >>> 7 ^ Al << 25;
    const MAJh = Ah & Bh ^ Ch & (Ah ^ Bh);
    const MAJl = Al & Bl ^ Cl & (Al ^ Bl);
    Hh = Gh;
    Hl = Gl;
    Gh = Fh;
    Gl = Fl;
    Fh = Eh;
    Fl = El;
    const el = (Dl >>> 0) + t1l;
    Eh = Dh + T1h + (el / 2 ** 32 | 0) | 0;
    El = el | 0;
    Dh = Ch;
    Dl = Cl;
    Ch = Bh;
    Cl = Bl;
    Bh = Ah;
    Bl = Al;
    const al = t1l + (S0l >>> 0) + (MAJl >>> 0);
    Ah = T1h + S0h + MAJh + (al / 2 ** 32 | 0) | 0;
    Al = al | 0;
  }
  let l = (S[1] >>> 0) + (Al >>> 0);
  S[0] += Ah + (l / 2 ** 32 | 0);
  S[1] = l;
  l = (S[3] >>> 0) + (Bl >>> 0);
  S[2] += Bh + (l / 2 ** 32 | 0);
  S[3] = l;
  l = (S[5] >>> 0) + (Cl >>> 0);
  S[4] += Ch + (l / 2 ** 32 | 0);
  S[5] = l;
  l = (S[7] >>> 0) + (Dl >>> 0);
  S[6] += Dh + (l / 2 ** 32 | 0);
  S[7] = l;
  l = (S[9] >>> 0) + (El >>> 0);
  S[8] += Eh + (l / 2 ** 32 | 0);
  S[9] = l;
  l = (S[11] >>> 0) + (Fl >>> 0);
  S[10] += Fh + (l / 2 ** 32 | 0);
  S[11] = l;
  l = (S[13] >>> 0) + (Gl >>> 0);
  S[12] += Gh + (l / 2 ** 32 | 0);
  S[13] = l;
  l = (S[15] >>> 0) + (Hl >>> 0);
  S[14] += Hh + (l / 2 ** 32 | 0);
  S[15] = l;
}
function sha512PaddedWord(input, len, pos) {
  if (pos + 4 <= len)
    return input[pos] << 24 | input[pos + 1] << 16 | input[pos + 2] << 8 | input[pos + 3];
  let word = 0;
  for (let k = 0; k < 4 && pos + k <= len; k++)
    word |= (pos + k < len ? input[pos + k] : 128) << 24 - 8 * k;
  return word;
}
function sha512OneShotCore(input, len, IV, outputLen, S, Wh, Wl) {
  S.set(IV);
  const end = len < 112 ? 128 : 256;
  for (let block = 0; block < end; block += 128) {
    for (let i = 0; i < 16; i++) {
      Wh[i] = sha512PaddedWord(input, len, block + i * 8);
      Wl[i] = sha512PaddedWord(input, len, block + i * 8 + 4);
    }
    if (block + 128 === end)
      Wl[15] = len * 8;
    sha512Compress(S, Wh, Wl);
  }
  const out = new Uint8Array(outputLen);
  for (let pos = 0; pos < outputLen; pos += 4)
    setBig32(out, pos, S[pos >>> 2]);
  return out;
}
function sha512HashOneShot(input, len, IV, outputLen) {
  const shared = !sha512OneShotBusy;
  const S = shared ? SHA512_S : new Int32Array(16);
  const Wh = shared ? SHA512_W_H : new Uint32Array(16);
  const Wl = shared ? SHA512_W_L : new Uint32Array(16);
  if (shared)
    sha512OneShotBusy = true;
  try {
    return sha512OneShotCore(input, len, IV, outputLen, S, Wh, Wl);
  } finally {
    clean(S, Wh, Wl);
    if (shared)
      sha512OneShotBusy = false;
  }
}
function sha512Wrap(stateful, IV) {
  const outputLen = stateful.outputLen;
  return _wrapShortHash(stateful, 239, (input, len) => sha512HashOneShot(input, len, IV, outputLen));
}
var SHA512_K, SHA512_W_H, SHA512_W_L, SHA512_S, sha512OneShotBusy, SHA2_64B, _SHA512, sha512;
var init_sha2 = __esm({
  "../dl/node_modules/@noble/hashes/sha2.js"() {
    init_md();
    init_utils();
    SHA512_K = /* @__PURE__ */ (() => {
      const K = new Uint32Array(160);
      const big = BigInt;
      const _2n5 = big(2);
      const _3n3 = big(3);
      const _2_32n = big(2 ** 32);
      for (let p = 2, i = 0; i < 160; p++) {
        let d = 2;
        while (p % d)
          d++;
        if (d < p)
          continue;
        const n = big(p) << big(192);
        let y = big(Math.ceil(Math.cbrt(p) * 2 ** 40)) << big(24);
        let x;
        do {
          x = y;
          y = (_2n5 * x + n / (x * x)) / _3n3;
        } while (y < x);
        K[i++] = Number(x / _2_32n);
        K[i++] = Number(x % _2_32n);
      }
      return K;
    })();
    SHA512_W_H = /* @__PURE__ */ new Uint32Array(16);
    SHA512_W_L = /* @__PURE__ */ new Uint32Array(16);
    SHA512_S = /* @__PURE__ */ new Int32Array(16);
    sha512OneShotBusy = false;
    SHA2_64B = class extends HashMD {
      constructor(outputLen, IV) {
        super(128, outputLen, 16, false);
        // Chaining value as sixteen high/low u32 halves: Ah, Al, Bh, Bl, ..., Hh, Hl. The shared
        // compressor updates it in place, so `process()` copies no state in or out. Int32Array matches
        // the compressor's other callers (one element type at every call site).
        __publicField(this, "S");
        this.S = new Int32Array(IV);
      }
      get() {
        return this.S;
      }
      _cloneInto(to) {
        (to ||= new this.constructor()).S.set(this.S);
        return this._cloneIntoMeta(to);
      }
      process(view, offset) {
        for (let i = 0; i < 16; i++, offset += 8) {
          SHA512_W_H[i] = view.getUint32(offset);
          SHA512_W_L[i] = view.getUint32(offset + 4);
        }
        sha512Compress(this.S, SHA512_W_H, SHA512_W_L);
      }
      roundClean() {
        clean(SHA512_W_H, SHA512_W_L);
      }
      destroy() {
        this.destroyed = true;
        clean(this.buffer, this.S);
      }
    };
    _SHA512 = class extends SHA2_64B {
      constructor() {
        super(64, SHA512_IV);
      }
    };
    sha512 = /* @__PURE__ */ sha512Wrap(
      /* @__PURE__ */ _createHasher(() => new _SHA512(), /* @__PURE__ */ oidNist(3)),
      SHA512_IV
    );
  }
});

// ../dl/node_modules/@noble/curves/utils.js
function aarray(item, title, inner = () => {
}) {
  if (!Array.isArray(item))
    throw new TypeError(`"${title}" expected array, got type=${typeof item}`);
  for (let i = 0; i < item.length; i++)
    inner(item[i], `${title}[${i}]`);
  return item;
}
function astring(value, title = "") {
  if (typeof value !== "string") {
    const prefix = title && `"${title}" `;
    throw new TypeError(prefix + "expected string, got type=" + typeof value);
  }
  return value;
}
function aobject2(value, title = "object") {
  if (value === null || typeof value !== "object" || Array.isArray(value) || ArrayBuffer.isView(value) || Object.prototype.toString.call(value) !== "[object Object]")
    throw new TypeError(title === "object" ? "expected valid options object" : `"${title}" expected object, got type=${typeof value}`);
  return value;
}
function _getOwnOption(options, key) {
  const o = options;
  if (hasOwn2(o, key))
    return options[key];
  if (!(key in o))
    return void 0;
  for (let p = Object.getPrototypeOf(o); p !== null; p = Object.getPrototypeOf(p)) {
    if (!hasOwn2(p, key))
      continue;
    if (p === Object.prototype)
      return void 0;
    throw new TypeError(`param "${String(key)}" is invalid: expected own property`);
  }
  return void 0;
}
function afunction(value, title) {
  if (typeof value !== "function")
    throw new TypeError(`"${title}" is invalid: expected function, got ${typeof value}`);
  return value;
}
function abool2(value, title = "") {
  if (typeof value !== "boolean")
    throw new TypeError(atitle2(title) + "expected boolean, got type=" + typeof value);
  return value;
}
function abignumber(n) {
  if (typeof n === "bigint") {
    if (!isPosBig(n))
      throw new RangeError("positive bigint expected, got " + n);
  } else
    anumber2(n);
  return n;
}
function asafenumber(value, title = "") {
  if (typeof value !== "number") {
    const prefix = title && `"${title}" `;
    throw new TypeError(prefix + "expected number, got type=" + typeof value);
  }
  if (!Number.isSafeInteger(value)) {
    const prefix = title && `"${title}" `;
    throw new RangeError(prefix + "expected safe integer, got " + value);
  }
}
function hexToNumber(hex) {
  if (typeof hex !== "string")
    throw new TypeError("hex string expected, got " + typeof hex);
  return hex === "" ? _0n : BigInt("0x" + hex);
}
function bytesToNumberBE(bytes) {
  return hexToNumber(bytesToHex(bytes));
}
function bytesToNumberLE(bytes) {
  return hexToNumber(bytesToHex(copyBytes2(abytes(bytes)).reverse()));
}
function numberToBytesBE(n, len) {
  anumber(len);
  if (len === 0)
    throw new Error("zero output length is invalid");
  n = abignumber(n);
  const expectedLen = len * 2;
  const hex = n.toString(16);
  if (hex.length > expectedLen)
    throw new RangeError("number is too large");
  return hexToBytes(hex.padStart(expectedLen, "0"));
}
function numberToBytesLE(n, len) {
  return numberToBytesBE(n, len).reverse();
}
function equalBytes(a, b) {
  a = abytes2(a);
  b = abytes2(b);
  if (a.length !== b.length)
    return false;
  let diff = 0;
  for (let i = 0; i < a.length; i++)
    diff |= a[i] ^ b[i];
  return diff === 0;
}
function copyBytes2(bytes) {
  return Uint8Array.from(abytes2(bytes));
}
function asciiToBytes(ascii) {
  if (typeof ascii !== "string")
    throw new TypeError("ascii string expected, got " + typeof ascii);
  return Uint8Array.from(ascii, (c, i) => {
    const charCode = c.charCodeAt(0);
    if (c.length !== 1 || charCode > 127) {
      throw new RangeError(`string contains non-ASCII character "${ascii[i]}" with code ${charCode} at position ${i}`);
    }
    return charCode;
  });
}
function isPosBig(n) {
  return typeof n === "bigint" && _0n <= n;
}
function inRange(n, min, max) {
  return isPosBig(n) && isPosBig(min) && isPosBig(max) && min <= n && n < max;
}
function aInRange(title, n, min, max) {
  if (!inRange(n, min, max))
    throw new RangeError("expected valid " + title + ": " + min + " <= n < " + max + ", got " + n);
}
function bitLen(n) {
  if (n < _0n)
    throw new Error("expected non-negative bigint, got " + n);
  return n === _0n ? 0 : n.toString(2).length;
}
function validateObject(object, fields = {}, optFields = {}, title = "object") {
  aobject2(object, title);
  aobject2(fields, "fields");
  aobject2(optFields, "optFields");
  function checkField(fieldName, expectedType, isOpt) {
    const label = title === "object" ? `param "${String(fieldName)}"` : `"${title}.${String(fieldName)}"`;
    let val;
    if (!isOpt && expectedType === "function") {
      val = object[fieldName];
    } else {
      try {
        val = _getOwnOption(object, fieldName);
      } catch {
        throw new TypeError(`${label} is invalid: expected own property`);
      }
    }
    if (isOpt && val === void 0)
      return;
    const current = typeof val;
    if (current !== expectedType || val === null)
      throw new TypeError(`${label} is invalid: expected ${expectedType}, got ${current}`);
  }
  const iter = (f, isOpt) => Object.entries(f).forEach(([k, v]) => checkField(k, v, isOpt));
  iter(fields, false);
  iter(optFields, true);
}
var abytes2, anumber2, hasOwn2, bytesToHex2, concatBytes2, hexToBytes2, isBytes2, randomBytes2, _0n, _1n, atitle2, bitMask, notImplemented;
var init_utils2 = __esm({
  "../dl/node_modules/@noble/curves/utils.js"() {
    init_utils();
    /*! noble-curves - MIT License (c) 2022 Paul Miller (paulmillr.com) */
    abytes2 = (value, length, title) => abytes(value, length, title);
    anumber2 = anumber;
    hasOwn2 = (o, k) => Object.prototype.hasOwnProperty.call(o, k);
    bytesToHex2 = bytesToHex;
    concatBytes2 = (...arrays) => concatBytes(...arrays);
    hexToBytes2 = (hex) => hexToBytes(hex);
    isBytes2 = isBytes;
    randomBytes2 = (bytesLength) => randomBytes(bytesLength);
    _0n = /* @__PURE__ */ BigInt(0);
    _1n = /* @__PURE__ */ BigInt(1);
    atitle2 = (title) => title ? `"${title}" ` : "";
    bitMask = (n) => {
      anumber2(n, "n");
      return (_1n << BigInt(n)) - _1n;
    };
    notImplemented = () => {
      throw new Error("not implemented");
    };
  }
});

// ../dl/node_modules/@noble/curves/abstract/modular.js
function mod(a, b) {
  if (b <= _0n2)
    throw new Error("mod: expected positive modulus, got " + b);
  const result = a % b;
  return result >= _0n2 ? result : b + result;
}
function pow(num, power, modulo) {
  if (modulo <= _1n2)
    throw new Error("pow: expected modulus > 1, got " + modulo);
  if (typeof power !== "bigint")
    throw new TypeError("invalid exponent: expected bigint, got " + typeof power);
  if (power < _0n2)
    throw new Error("invalid exponent, negatives unsupported");
  if (power === _0n2)
    return _1n2;
  if (power === _1n2)
    return num;
  let d = num % modulo;
  if (d < _0n2)
    d += modulo;
  if (power < POW_WINDOWED_MIN) {
    let p2 = _1n2;
    while (power > _0n2) {
      if (power & _1n2)
        p2 = p2 * d % modulo;
      d = d * d % modulo;
      power >>= _1n2;
    }
    return p2;
  }
  const digits = [];
  while (power > _0n2) {
    digits.push(Number(power & _15n));
    power >>= _4n;
  }
  const table = new Array(16);
  table[0] = _1n2;
  table[1] = d;
  for (let i = 2; i < 16; i++)
    table[i] = table[i - 1] * d % modulo;
  let p = table[digits[digits.length - 1]];
  for (let w = digits.length - 2; w >= 0; w--) {
    p = p * p % modulo;
    p = p * p % modulo;
    p = p * p % modulo;
    p = p * p % modulo;
    const digit = digits[w];
    if (digit !== 0)
      p = p * table[digit] % modulo;
  }
  return p;
}
function pow2(x, power, modulo) {
  if (modulo <= _1n2)
    throw new Error("pow2: expected modulus > 1, got " + modulo);
  if (power < _0n2)
    throw new Error("pow2: expected non-negative exponent, got " + power);
  let res = x;
  while (power-- > _0n2) {
    res *= res;
    res %= modulo;
  }
  return res;
}
function invert(number, modulo) {
  if (number === _0n2)
    throw new Error("invert: expected non-zero number");
  if (modulo <= _1n2)
    throw new Error("invert: expected modulus > 1, got " + modulo);
  let a = mod(number, modulo);
  let b = modulo;
  let x = _0n2, u = _1n2;
  while (a !== _0n2) {
    const q = b / a;
    const r = b - a * q;
    const m = x - u * q;
    b = a, a = r, x = u, u = m;
  }
  const gcd = b;
  if (gcd !== _1n2)
    throw new Error("invert: does not exist");
  return mod(x, modulo);
}
function invertCt(a, prime) {
  if (prime <= _1n2)
    throw new Error("invertCt: expected prime modulus > 1, got " + prime);
  const an = mod(a, prime);
  if (an === _0n2)
    throw new Error("invertCt: expected non-zero number");
  const inverse = pow(an, prime - _2n, prime);
  if (mod(an * inverse, prime) !== _1n2)
    throw new Error("invertCt: does not exist");
  return inverse;
}
function assertIsSquare(Fp2, root, n) {
  const F = Fp2;
  if (!F.eql(F.sqr(root), n))
    throw new Error("Cannot find square root");
}
function aoddModulus(order, fnName) {
  if ((order & _1n2) === _0n2)
    throw new Error(fnName + ": expected odd modulus, got " + order);
}
function sqrt3mod4(Fp2, n) {
  const F = Fp2;
  const p1div4 = (F.ORDER + _1n2) / _4n;
  const root = F.pow(n, p1div4);
  assertIsSquare(F, root, n);
  return root;
}
function sqrt5mod8(Fp2, n) {
  const F = Fp2;
  const p5div8 = (F.ORDER - _5n) / _8n;
  const n2 = F.mul(n, _2n);
  const v = F.pow(n2, p5div8);
  const nv = F.mul(n, v);
  const i = F.mul(F.mul(nv, _2n), v);
  const root = F.mul(nv, F.sub(i, F.ONE));
  assertIsSquare(F, root, n);
  return root;
}
function sqrt9mod16(P) {
  const Fp_ = Field(P);
  const tn = tonelliShanks(P);
  const c1 = tn(Fp_, Fp_.neg(Fp_.ONE));
  const c2 = tn(Fp_, c1);
  const c3 = tn(Fp_, Fp_.neg(c1));
  const c4 = (P + _7n) / _16n;
  return ((Fp2, n) => {
    const F = Fp2;
    let tv1 = F.pow(n, c4);
    let tv2 = F.mul(tv1, c1);
    const tv3 = F.mul(tv1, c2);
    const tv4 = F.mul(tv1, c3);
    const e1 = F.eql(F.sqr(tv2), n);
    const e2 = F.eql(F.sqr(tv3), n);
    tv1 = F.cmov(tv1, tv2, e1);
    tv2 = F.cmov(tv4, tv3, e2);
    const e3 = F.eql(F.sqr(tv2), n);
    const root = F.cmov(tv1, tv2, e3);
    assertIsSquare(F, root, n);
    return root;
  });
}
function tonelliShanks(P) {
  if (P < _3n)
    throw new Error("sqrt is not defined for small field");
  aoddModulus(P, "tonelliShanks");
  let Q = P - _1n2;
  let S = 0;
  while (Q % _2n === _0n2) {
    Q /= _2n;
    S++;
  }
  let Z = _2n;
  const _Fp = Field(P);
  while (FpLegendre(_Fp, Z) === 1) {
    if (Z++ > 1e3)
      throw new Error("Cannot find square root: probably non-prime P");
  }
  if (S === 1)
    return sqrt3mod4;
  let cc = _Fp.pow(Z, Q);
  const Q1div2 = (Q + _1n2) / _2n;
  return function tonelliSlow(Fp2, n) {
    const F = Fp2;
    if (F.is0(n))
      return n;
    if (FpLegendre(F, n) !== 1)
      throw new Error("Cannot find square root");
    let M = S;
    let c = F.mul(F.ONE, cc);
    let t = F.pow(n, Q);
    let R = F.pow(n, Q1div2);
    while (!F.eql(t, F.ONE)) {
      if (F.is0(t))
        throw new Error("Cannot find square root: probably non-prime P");
      let i = 1;
      let t_tmp = F.sqr(t);
      while (!F.eql(t_tmp, F.ONE)) {
        i++;
        t_tmp = F.sqr(t_tmp);
        if (i === M)
          throw new Error("Cannot find square root");
      }
      const exponent = _1n2 << BigInt(M - i - 1);
      const b = F.pow(c, exponent);
      M = i;
      c = F.sqr(b);
      t = F.mul(t, c);
      R = F.mul(R, b);
    }
    return R;
  };
}
function FpSqrt(P) {
  aoddModulus(P, "Fp.sqrt");
  if (P % _4n === _3n)
    return sqrt3mod4;
  if (P % _8n === _5n)
    return sqrt5mod8;
  if (P % _16n === _9n)
    return sqrt9mod16(P);
  return tonelliShanks(P);
}
function validateField(field) {
  aobject2(field, "field");
  if (typeof field.ORDER !== "bigint")
    throw new TypeError('param "ORDER" is invalid: expected bigint, got ' + typeof field.ORDER);
  asafenumber(field.BYTES, "BYTES");
  asafenumber(field.BITS, "BITS");
  for (const name of FIELD_FIELDS)
    afunction(field[name], "field." + name);
  if (field.BYTES < 1 || field.BITS < 1)
    throw new Error("invalid field: expected BYTES/BITS > 0");
  if (field.ORDER <= _1n2)
    throw new Error("invalid field: expected ORDER > 1, got " + field.ORDER);
  return field;
}
function FpInvertBatch(Fp2, nums, passZero = false) {
  validateField(Fp2);
  aarray(nums, "nums");
  abool2(passZero, "passZero");
  const F = Fp2;
  const inverted = new Array(nums.length).fill(passZero ? F.ZERO : void 0);
  const multipliedAcc = nums.reduce((acc, num, i) => {
    if (F.is0(num))
      return acc;
    inverted[i] = acc;
    return F.mul(acc, num);
  }, F.ONE);
  const invertedAcc = F.inv(multipliedAcc);
  nums.reduceRight((acc, num, i) => {
    if (F.is0(num))
      return acc;
    inverted[i] = F.mul(acc, inverted[i]);
    return F.mul(acc, num);
  }, invertedAcc);
  return inverted;
}
function FpLegendre(Fp2, n) {
  validateField(Fp2);
  const F = Fp2;
  aoddModulus(F.ORDER, "FpLegendre");
  const p1mod2 = (F.ORDER - _1n2) / _2n;
  const powered = F.pow(n, p1mod2);
  const yes = F.eql(powered, F.ONE);
  const zero = F.eql(powered, F.ZERO);
  const no = F.eql(powered, F.neg(F.ONE));
  if (!yes && !zero && !no)
    throw new Error("invalid Legendre symbol result");
  return yes ? 1 : zero ? 0 : -1;
}
function nLength(n, nBitLength) {
  if (nBitLength !== void 0)
    anumber2(nBitLength);
  if (n <= _0n2)
    throw new Error("invalid n length: expected positive n, got " + n);
  if (nBitLength !== void 0 && nBitLength < 1)
    throw new Error("invalid n length: expected positive bit length, got " + nBitLength);
  const bits = bitLen(n);
  if (nBitLength !== void 0 && nBitLength < bits)
    throw new Error(`invalid n length: expected nBitLength (${nBitLength}) >= bitLen(n) (${bits})`);
  const _nBitLength = nBitLength !== void 0 ? nBitLength : bits;
  const nByteLength = Math.ceil(_nBitLength / 8);
  return { nBitLength: _nBitLength, nByteLength };
}
function Field(ORDER, opts = {}) {
  Object.freeze(_Field.prototype);
  return new _Field(ORDER, opts);
}
function FpSqrtEven(Fp2, elm) {
  validateField(Fp2);
  const F = Fp2;
  if (!F.isOdd)
    throw new Error("Field doesn't have isOdd");
  const root = F.sqrt(elm);
  return F.isOdd(root) ? F.neg(root) : root;
}
function getFieldBytesLength(fieldOrder) {
  if (typeof fieldOrder !== "bigint")
    throw new Error("field order must be bigint");
  if (fieldOrder <= _1n2)
    throw new Error("field order must be greater than 1");
  const bitLength = bitLen(fieldOrder - _1n2);
  return Math.ceil(bitLength / 8);
}
function getMinHashLength(fieldOrder) {
  const length = getFieldBytesLength(fieldOrder);
  return length + Math.ceil(length / 2);
}
function mapHashToField(key, fieldOrder, isLE3 = false) {
  abytes2(key);
  abool2(isLE3, "isLE");
  const len = key.length;
  const fieldLen = getFieldBytesLength(fieldOrder);
  const minLen = Math.max(getMinHashLength(fieldOrder), 16);
  if (len < minLen || len > 1024)
    throw new Error("expected " + minLen + "-1024 bytes of input, got " + len);
  const num = isLE3 ? bytesToNumberLE(key) : bytesToNumberBE(key);
  const reduced = mod(num, fieldOrder - _1n2) + _1n2;
  return isLE3 ? numberToBytesLE(reduced, fieldLen) : numberToBytesBE(reduced, fieldLen);
}
var _0n2, _1n2, _2n, _3n, _4n, _5n, _7n, _8n, _9n, _15n, _16n, POW_WINDOWED_MIN, isNegativeLE, FIELD_FIELDS, FIELD_SQRT, _Field;
var init_modular = __esm({
  "../dl/node_modules/@noble/curves/abstract/modular.js"() {
    init_utils2();
    /*! noble-curves - MIT License (c) 2022 Paul Miller (paulmillr.com) */
    _0n2 = /* @__PURE__ */ BigInt(0);
    _1n2 = /* @__PURE__ */ BigInt(1);
    _2n = /* @__PURE__ */ BigInt(2);
    _3n = /* @__PURE__ */ BigInt(3);
    _4n = /* @__PURE__ */ BigInt(4);
    _5n = /* @__PURE__ */ BigInt(5);
    _7n = /* @__PURE__ */ BigInt(7);
    _8n = /* @__PURE__ */ BigInt(8);
    _9n = /* @__PURE__ */ BigInt(9);
    _15n = /* @__PURE__ */ BigInt(15);
    _16n = /* @__PURE__ */ BigInt(16);
    POW_WINDOWED_MIN = /* @__PURE__ */ BigInt("0x10000000000000000");
    isNegativeLE = (num, modulo) => (mod(num, modulo) & _1n2) === _1n2;
    FIELD_FIELDS = [
      "create",
      "isValid",
      "is0",
      "neg",
      "inv",
      "sqrt",
      "sqr",
      "eql",
      "add",
      "sub",
      "mul",
      "pow",
      "div",
      "addN",
      "subN",
      "mulN",
      "sqrN"
    ];
    FIELD_SQRT = /* @__PURE__ */ new WeakMap();
    _Field = class {
      constructor(ORDER, opts = {}) {
        __publicField(this, "ORDER");
        __publicField(this, "BITS");
        __publicField(this, "BYTES");
        __publicField(this, "isLE");
        __publicField(this, "ZERO", _0n2);
        __publicField(this, "ONE", _1n2);
        __publicField(this, "_lengths");
        __publicField(this, "_mod");
        if (ORDER <= _1n2)
          throw new Error("invalid field: expected ORDER > 1, got " + ORDER);
        let _nbitLength = void 0;
        this.isLE = false;
        validateObject(opts, {}, {
          BITS: "number",
          sqrt: "function",
          isLE: "boolean",
          allowedLengths: "object",
          modFromBytes: "boolean"
        });
        const BITS = _getOwnOption(opts, "BITS");
        const sqrt = _getOwnOption(opts, "sqrt");
        const isLE3 = _getOwnOption(opts, "isLE");
        const allowedLengths = _getOwnOption(opts, "allowedLengths");
        const modFromBytes = _getOwnOption(opts, "modFromBytes");
        if (typeof BITS === "number")
          _nbitLength = BITS;
        if (typeof sqrt === "function")
          Object.defineProperty(this, "sqrt", { value: sqrt, enumerable: true });
        if (typeof isLE3 === "boolean")
          this.isLE = isLE3;
        if (allowedLengths)
          this._lengths = Object.freeze(allowedLengths.slice());
        if (typeof modFromBytes === "boolean")
          this._mod = modFromBytes;
        const { nBitLength, nByteLength } = nLength(ORDER, _nbitLength);
        if (nByteLength > 2048)
          throw new Error("invalid field: expected ORDER of <= 2048 bytes");
        this.ORDER = ORDER;
        this.BITS = nBitLength;
        this.BYTES = nByteLength;
        Object.freeze(this);
      }
      create(num) {
        return mod(num, this.ORDER);
      }
      isValid(num) {
        if (typeof num !== "bigint")
          throw new TypeError("invalid field element: expected bigint, got " + typeof num);
        return _0n2 <= num && num < this.ORDER;
      }
      is0(num) {
        return num === _0n2;
      }
      // is valid and invertible
      isValidNot0(num) {
        return !this.is0(num) && this.isValid(num);
      }
      isOdd(num) {
        return (num & _1n2) === _1n2;
      }
      neg(num) {
        return mod(-num, this.ORDER);
      }
      eql(lhs, rhs) {
        return lhs === rhs;
      }
      sqr(num) {
        return mod(num * num, this.ORDER);
      }
      add(lhs, rhs) {
        return mod(lhs + rhs, this.ORDER);
      }
      sub(lhs, rhs) {
        return mod(lhs - rhs, this.ORDER);
      }
      mul(lhs, rhs) {
        return mod(lhs * rhs, this.ORDER);
      }
      pow(num, power) {
        return pow(num, power, this.ORDER);
      }
      div(lhs, rhs) {
        return mod(lhs * invert(rhs, this.ORDER), this.ORDER);
      }
      // Same as above, but doesn't normalize
      sqrN(num) {
        return num * num;
      }
      addN(lhs, rhs) {
        return lhs + rhs;
      }
      subN(lhs, rhs) {
        return lhs - rhs;
      }
      mulN(lhs, rhs) {
        return lhs * rhs;
      }
      inv(num) {
        return invert(num, this.ORDER);
      }
      sqrt(num) {
        let sqrt = FIELD_SQRT.get(this);
        if (!sqrt)
          FIELD_SQRT.set(this, sqrt = FpSqrt(this.ORDER));
        return sqrt(this, num);
      }
      toBytes(num) {
        return this.isLE ? numberToBytesLE(num, this.BYTES) : numberToBytesBE(num, this.BYTES);
      }
      fromBytes(bytes, skipValidation = false) {
        abytes2(bytes);
        abool2(skipValidation, "skipValidation");
        const { _lengths: allowedLengths, BYTES, isLE: isLE3, ORDER, _mod: modFromBytes } = this;
        if (allowedLengths) {
          if (bytes.length < 1 || !allowedLengths.includes(bytes.length) || bytes.length > BYTES) {
            throw new Error("Field.fromBytes: expected " + allowedLengths + " bytes, got " + bytes.length);
          }
          const padded = new Uint8Array(BYTES);
          padded.set(bytes, isLE3 ? 0 : padded.length - bytes.length);
          bytes = padded;
        }
        if (bytes.length !== BYTES)
          throw new Error("Field.fromBytes: expected " + BYTES + " bytes, got " + bytes.length);
        let scalar = isLE3 ? bytesToNumberLE(bytes) : bytesToNumberBE(bytes);
        if (modFromBytes)
          scalar = mod(scalar, ORDER);
        if (!skipValidation) {
          if (!this.isValid(scalar))
            throw new Error("invalid field element: outside of range 0..ORDER");
        }
        return scalar;
      }
      // TODO: we don't need it here, move out to separate fn
      invertBatch(lst) {
        return FpInvertBatch(this, lst, true);
      }
      // We can't move this out because Fp6, Fp12 implement it
      // and it's unclear what to return in there.
      cmov(a, b, condition) {
        abool2(condition, "condition");
        return condition ? b : a;
      }
    };
  }
});

// ../dl/node_modules/@noble/curves/abstract/curve.js
function validatePointCons(Point) {
  const pc = Point;
  if (typeof pc !== "function")
    throw new TypeError('"Point" expected constructor, got type=' + typeof Point);
  afunction(pc.fromAffine, "Point.fromAffine");
  afunction(pc.fromBytes, "Point.fromBytes");
  afunction(pc.fromHex, "Point.fromHex");
  aobject2(pc.BASE, "Point.BASE");
  aobject2(pc.ZERO, "Point.ZERO");
  validateField(pc.Fp);
  validateField(pc.Fn);
}
function normalizeZ(c, points) {
  validatePointCons(c);
  validateMSMPoints(points, c);
  const invertedZs = FpInvertBatch(c.Fp, points.map((p) => p.Z));
  return points.map((p, i) => c.fromAffine(p.toAffine(invertedZs[i])));
}
function validateW(W, bits, min = 1) {
  anumber2(W, "windowSize");
  if (W < min || W > bits)
    throw new RangeError("invalid window size, expected [" + min + ".." + bits + "], got W=" + W);
}
function validateTableBytes(numPoints, fpBytes) {
  const bytes = numPoints * (4 * fpBytes + 128);
  if (bytes > TABLE_BYTES_MAX)
    throw new RangeError("invalid window size: table would need ~" + Math.ceil(bytes / 2 ** 20) + " MiB, max " + TABLE_BYTES_MAX / 2 ** 20 + " MiB");
}
function probeRandomBytes(randomBytes4, length) {
  if (randomBytes4 === void 0)
    return void 0;
  afunction(randomBytes4, "randomBytes");
  try {
    const probe = randomBytes4(length);
    if (!isBytes2(probe) || probe.length !== length)
      return void 0;
  } catch {
    return void 0;
  }
  return randomBytes4;
}
function validateMSMPoints(points, c) {
  aarray(points, "points");
  points.forEach((p, i) => {
    if (!(p instanceof c))
      throw new Error("invalid point at index " + i);
  });
}
function validateMSMScalars(scalars, field, maxScalar) {
  if (!Array.isArray(scalars))
    throw new Error("array of scalars expected");
  scalars.forEach((s, i) => {
    const ok = maxScalar === void 0 ? field.isValid(s) : isPosBig(s) && s < maxScalar;
    if (!ok)
      throw new Error("invalid scalar at index " + i);
  });
}
function getWindowSize(P) {
  return pointWindowSizes.get(P) || 1;
}
function oddMultiples(p, size) {
  const dbl = p.double();
  const t = [p];
  for (let j = 1; j < size; j++)
    t.push(t[j - 1].add(dbl));
  return t;
}
function wnafDigits(n, W) {
  const size = 2 ** W;
  const half = size / 2;
  const mask = BigInt(size - 1);
  const d = [];
  while (n > _0n3) {
    let w = 0;
    if (n & _1n3) {
      w = Number(n & mask);
      if (w >= half)
        w -= size;
      n -= BigInt(w);
    }
    d.push(w);
    n >>= _1n3;
  }
  return d;
}
function signedWindowDigits(n, W, windows) {
  const size = 2 ** W;
  const half = size / 2;
  const mask = BigInt(size - 1);
  const shiftBy = BigInt(W);
  const d = [];
  for (let w = 0; w < windows; w++) {
    let v = Number(n & mask);
    n >>= shiftBy;
    if (v > half) {
      v -= size;
      n += _1n3;
    }
    d.push(v);
  }
  if (n !== _0n3)
    throw new Error("invalid wnaf");
  return d;
}
function wnafWalk(zero, tables, digits) {
  let max = 0;
  for (const d of digits)
    max = Math.max(max, d.length);
  let acc = zero;
  for (let bit = max - 1; bit >= 0; bit--) {
    if (bit !== max - 1)
      acc = acc.double();
    for (let i = 0; i < digits.length; i++) {
      const w = digits[i][bit];
      if (w) {
        const item = tables[i][Math.abs(w) - 1 >> 1];
        acc = acc.add(w < 0 ? item.negate() : item);
      }
    }
  }
  return acc;
}
function mulAddUnsafe(c, points, scalars, allowOversized = false) {
  validatePointCons(c);
  validateMSMPoints(points, c);
  abool2(allowOversized, "allowOversized");
  validateMSMScalars(scalars, c.Fn, allowOversized ? c.Fn.ORDER ** _4n2 : void 0);
  if (points.length !== scalars.length)
    throw new Error("arrays of points and scalars must have equal length");
  const tables = points.map((p) => oddMultiples(p, 4));
  const digits = scalars.map((n) => wnafDigits(n, 4));
  return wnafWalk(c.ZERO, tables, digits);
}
function createField(order, field, isLE3) {
  if (field) {
    if (field.ORDER !== order)
      throw new Error("Field.ORDER must match order: Fp == p, Fn == n");
    validateField(field);
    return field;
  } else {
    return Field(order, { isLE: isLE3 });
  }
}
function createCurveFields(type, CURVE, curveOpts = {}, FpFnLE) {
  if (type !== "weierstrass" && type !== "edwards")
    throw new Error('expected curve type "weierstrass" or "edwards"');
  if (FpFnLE === void 0)
    FpFnLE = type === "edwards";
  if (!CURVE || typeof CURVE !== "object")
    throw new Error(`expected valid ${type} CURVE object`);
  validateObject(curveOpts);
  const _b = type === "weierstrass" ? "b" : "d";
  const own = {};
  for (const p of ["p", "n", "h", "Gx", "Gy", "a", _b]) {
    const val = _getOwnOption(CURVE, p);
    if (val !== void 0)
      own[p] = val;
  }
  for (const p of ["p", "n", "h"]) {
    const val = own[p];
    if (!(isPosBig(val) && val !== _0n3))
      throw new Error(`CURVE.${p} must be positive bigint`);
  }
  const Fp2 = createField(own.p, _getOwnOption(curveOpts, "Fp"), FpFnLE);
  const Fn2 = createField(own.n, _getOwnOption(curveOpts, "Fn"), FpFnLE);
  for (const p of ["Gx", "Gy", "a", _b]) {
    if (!Fp2.isValid(own[p]))
      throw new Error(`CURVE.${p} must be valid field element of CURVE.Fp`);
  }
  CURVE = Object.freeze({ ...CURVE, ...own });
  return { CURVE, Fp: Fp2, Fn: Fn2 };
}
function createKeygen(randomSecretKey, getPublicKey) {
  return function keygen(seed) {
    const secretKey = randomSecretKey(seed);
    return { secretKey, publicKey: getPublicKey(secretKey) };
  };
}
var _0n3, _1n3, _4n2, BLIND_BYTES, BLIND_BITS, FW_WINDOW, TABLE_BYTES_MAX, pointWindowSizes, ScalarMultiplier;
var init_curve = __esm({
  "../dl/node_modules/@noble/curves/abstract/curve.js"() {
    init_utils2();
    init_modular();
    /*! noble-curves - MIT License (c) 2022 Paul Miller (paulmillr.com) */
    _0n3 = /* @__PURE__ */ BigInt(0);
    _1n3 = /* @__PURE__ */ BigInt(1);
    _4n2 = /* @__PURE__ */ BigInt(4);
    BLIND_BYTES = 16;
    BLIND_BITS = 128;
    FW_WINDOW = 5;
    TABLE_BYTES_MAX = /* @__PURE__ */ (() => 2 ** 31)();
    pointWindowSizes = /* @__PURE__ */ new WeakMap();
    ScalarMultiplier = class {
      // Parametrized with a given Point class (not individual point)
      constructor(Point, randomBytes4) {
        __publicField(this, "Point");
        __publicField(this, "BASE");
        __publicField(this, "ZERO");
        __publicField(this, "randomBytes");
        __publicField(this, "wnafPrecomputes", /* @__PURE__ */ new WeakMap());
        __publicField(this, "baseCanBeBlinded");
        __publicField(this, "bits");
        validatePointCons(Point);
        this.randomBytes = probeRandomBytes(randomBytes4, BLIND_BYTES);
        this.Point = Point;
        this.BASE = Point.BASE;
        this.ZERO = Point.ZERO;
        this.bits = Point.Fn.BITS;
      }
      /**
       * Creates a signed fixed-window wNAF precomputation table: for every window w, the
       * multiples `[1..2^(W−1)]⋅2^(w⋅W)⋅P`, flattened. All doublings are baked into the table,
       * so cached multiplication is additions-only. `windows = ceil(bits/W) + 1`: the extra
       * window absorbs the final carry of signed-digit recoding.
       * For a 256-bit curve and W=6, the table is 44⋅32 = 1408 points.
       * @param point - Point instance
       * @param W - window size
       * @param bits - scalar bitlength the table must cover
       */
      buildWnafTable(point, W, bits) {
        const windows = Math.ceil(bits / W) + 1;
        const half = 2 ** (W - 1);
        const comp = [];
        let base = point;
        for (let w = 0; w < windows; w++) {
          let acc = base;
          for (let i = 0; i < half; i++) {
            comp.push(acc);
            acc = acc.add(base);
          }
          base = comp[comp.length - 1].double();
        }
        return { W, bits, windows, comp };
      }
      /**
       * Implements ec multiplication using precomputed signed fixed-window wNAF tables.
       * Constant-time: fixed window count with one table addition per window — zero digits feed
       * the fake accumulator — and no doublings; the lookup scans the whole window slice.
       * Scalar bounds are validated by the public entry points ({@link ScalarMultiplier.mulCT},
       * {@link ScalarMultiplier.mulCTBlinded}, {@link ScalarMultiplier.mulUnsafe});
       * signedWindowDigits throws if `n` exceeds the table.
       * @returns real and fake (for const-time) points
       */
      wnafCachedCT(precomputes, n) {
        const { W, windows, comp } = precomputes;
        const half = 2 ** (W - 1);
        const digits = signedWindowDigits(n, W, windows);
        let p = this.ZERO;
        let f = this.BASE;
        for (let w = 0; w < windows; w++) {
          const digit = digits[w];
          const start = w * half;
          const idx = Math.abs(digit) - 1;
          let sel = comp[start];
          for (let i = 1; i < half; i++)
            sel = i === idx ? comp[start + i] : sel;
          const neg = sel.negate();
          if (digit === 0)
            f = f.add(comp[start]);
          else
            p = p.add(digit < 0 ? neg : sel);
        }
        return { p, f };
      }
      // Cache key is point identity plus (W, bits); at most two entries exist per point (public-width
      // `Fn.BITS` and blinded `Fn.BITS + BLIND_BITS`). Callers must not reuse the same point with
      // incompatible `transform(...)` layouts and expect a separate cache entry.
      getWnafPrecomputes(W, point, bits, transform) {
        let entries = this.wnafPrecomputes.get(point);
        let comp = entries?.find((entry) => entry.W === W && entry.bits === bits);
        if (!comp) {
          comp = this.buildWnafTable(point, W, bits);
          if (typeof transform === "function")
            comp = { ...comp, comp: transform(comp.comp) };
          if (!entries) {
            entries = [];
            this.wnafPrecomputes.set(point, entries);
          }
          entries.push(comp);
        }
        return comp;
      }
      assertPoint(point) {
        if (!(point instanceof this.Point))
          throw new TypeError('"point" expected Point instance, got type=' + typeof point);
      }
      // Shared prologue of the constant-time entry points. Rejects scalar 0: in key/signature-style
      // callers a zero scalar means broken upstream plumbing, and concrete Points already reject it.
      // Uses inRange instead of Fn.isValidNot0: validateField() only certifies the arithmetic subset.
      validateMulInput(point, scalar) {
        this.assertPoint(point);
        if (!inRange(scalar, _1n3, this.Point.Fn.ORDER))
          throw new Error("invalid scalar");
      }
      // Constant-time dispatch shared by mulCT / mulCTBlinded. Un-precomputed points (W===1, e.g.
      // ECDH peer keys) skip building a throwaway cached table in favor of a small fixed-window
      // multiply. `n` must be < 2^bits.
      runCT(point, n, bits, transform) {
        const W = getWindowSize(point);
        if (W === 1)
          return this.fixedWindowCT(point, n, bits);
        return this.wnafCachedCT(this.getWnafPrecomputes(W, point, bits, transform), n);
      }
      mulCT(point, scalar, transform) {
        this.validateMulInput(point, scalar);
        return this.runCT(point, scalar, this.bits, transform);
      }
      mulCTBlinded(point, scalar, transform) {
        this.validateMulInput(point, scalar);
        if (this.randomBytes === void 0)
          throw new Error("randomBytes is required for scalar blinding");
        const bits = this.Point.Fn.BITS + BLIND_BITS;
        const blind = this.randomBytes(BLIND_BYTES);
        if (!isBytes2(blind) || blind.length !== BLIND_BYTES)
          throw new Error("randomBytes returned invalid byte array");
        blind[0] = blind[0] & 63 | 128;
        const n = scalar + bytesToNumberBE(blind) * this.Point.Fn.ORDER;
        return this.runCT(point, n, bits, transform);
      }
      /**
       * Constant-time multiplication `n*point` for an un-precomputed point, via a small fixed window.
       * A cached wNAF table only pays off when reused; a flat 2^FW_WINDOW table (`size-1` adds) is
       * far cheaper to build for a single use. The point-operation sequence is independent of `n`:
       * build the table, then per window exactly FW_WINDOW doublings, a data-oblivious scan over
       * every table entry, and one addition (adds the identity when the window digit is 0 — never
       * skipped).
       *
       * `n` must be `< 2^bits`. Assumes complete addition (adding the identity costs the same as any
       * add), which holds for the Weierstrass/Edwards point types used here. The table is left in
       * projective form (no normalizeZ): normalizing this small a table costs more than the
       * mixed-add savings it would buy for a single multiply.
       * @returns real point `p`; `f` duplicates it only to match {@link wnafCachedCT}'s return shape
       * (this path needs no fake accumulator — its op-count is already scalar-independent).
       */
      fixedWindowCT(point, n, bits) {
        const W = FW_WINDOW;
        const size = 1 << W;
        const mask = bitMask(W);
        const table = new Array(size);
        table[0] = this.ZERO;
        for (let i = 1; i < size; i++)
          table[i] = table[i - 1].add(point);
        const windows = Math.ceil(bits / W);
        let acc = this.ZERO;
        for (let window = windows - 1; window >= 0; window--) {
          if (window !== windows - 1)
            for (let d = 0; d < W; d++)
              acc = acc.double();
          const digit = Number(n >> BigInt(window * W) & mask);
          let sel = table[0];
          for (let i = 1; i < size; i++)
            sel = i === digit ? table[i] : sel;
          acc = acc.add(sel);
        }
        return { p: acc, f: acc };
      }
      shouldBlind(point, cofactor) {
        if (this.randomBytes === void 0)
          return false;
        if (cofactor === _1n3)
          return true;
        if (point !== this.BASE)
          return false;
        if (this.baseCanBeBlinded === void 0)
          this.baseCanBeBlinded = this.mulUnsafe(this.BASE, this.Point.Fn.ORDER).is0();
        return this.baseCanBeBlinded;
      }
      mulSecret(point, scalar, cofactor, transform) {
        return this.shouldBlind(point, cofactor) ? this.mulCTBlinded(point, scalar, transform) : this.mulCT(point, scalar, transform);
      }
      mulUnsafe(point, scalar, transform) {
        this.assertPoint(point);
        if (!isPosBig(scalar))
          throw new Error("invalid scalar");
        const W = getWindowSize(point);
        if (W === 1 || scalar >= this.Point.Fn.ORDER)
          return mulAddUnsafe(this.Point, [point], [scalar], true);
        const precomputes = this.getWnafPrecomputes(W, point, this.bits, transform);
        return this.wnafCachedCT(precomputes, scalar).p;
      }
      // Remembers the window size used for precomputed wNAF multiplication of the given point
      // and drops any previously built tables. Usually only the base point is precomputed.
      // W=1 resets the point to the un-precomputed (table-less) paths.
      // W is additionally capped so tables stay under ~2 GiB ({@link TABLE_BYTES_MAX}).
      setWindowSize(point, W) {
        this.assertPoint(point);
        validateW(W, this.bits);
        const windows = Math.ceil((this.bits + BLIND_BITS) / W) + 1;
        validateTableBytes(windows * 2 ** (W - 1), this.Point.Fp.BYTES);
        pointWindowSizes.set(point, W);
        this.wnafPrecomputes.delete(point);
      }
      // True when a window size is set: tables themselves are built lazily on first multiply.
      hasWindowSize(point) {
        return getWindowSize(point) !== 1;
      }
    };
  }
});

// ../dl/node_modules/@noble/curves/abstract/edwards.js
function isEdValidXY(Fp2, CURVE, x, y) {
  const x2 = Fp2.sqr(x);
  const y2 = Fp2.sqr(y);
  const left = Fp2.add(Fp2.mul(CURVE.a, x2), y2);
  const right = Fp2.add(Fp2.ONE, Fp2.mul(CURVE.d, Fp2.mul(x2, y2)));
  return Fp2.eql(left, right);
}
function edwards(params, extraOpts = {}) {
  validateObject(extraOpts, {}, { FpFnLE: "boolean" }, "extraOpts");
  const opts = extraOpts;
  const validated = createCurveFields("edwards", params, opts, _getOwnOption(opts, "FpFnLE"));
  const { Fp: Fp2, Fn: Fn2 } = validated;
  let CURVE = validated.CURVE;
  const { h: cofactor } = CURVE;
  if (FpLegendre(Fp2, CURVE.a) !== 1)
    throw new Error("edwards: CURVE.a must be a square in Fp for complete addition formulas");
  if (FpLegendre(Fp2, CURVE.d) !== -1)
    throw new Error("edwards: CURVE.d must be a non-square in Fp for complete addition formulas");
  validateObject(opts, {}, { uvRatio: "function", randomBytes: "function" });
  const randomBytes4 = _getOwnOption(opts, "randomBytes") ?? randomBytes2;
  const uvRatioOpt = _getOwnOption(opts, "uvRatio");
  const MASK = _2n2 << BigInt(Fp2.BYTES * 8) - _1n4;
  if (!Fp2.isLE)
    throw new RangeError("edwards: Fp must be little-endian");
  if (Fp2.ORDER >= MASK >> _1n4)
    throw new RangeError("edwards: Fp needs a spare top bit for the sign of x, use wider Fp");
  function isOdd(n) {
    if (!Fp2.isOdd)
      throw new Error("Field does not have .isOdd()");
    return Fp2.isOdd(n);
  }
  const uvRatio2 = uvRatioOpt === void 0 ? (u, v) => {
    try {
      return { isValid: true, value: Fp2.sqrt(Fp2.div(u, v)) };
    } catch (e) {
      return { isValid: false, value: _0n4 };
    }
  } : uvRatioOpt;
  if (!isEdValidXY(Fp2, CURVE, CURVE.Gx, CURVE.Gy))
    throw new Error("bad curve params: generator point");
  const mulA = Fp2.eql(CURVE.a, Fp2.neg(Fp2.ONE)) ? (x) => Fp2.neg(x) : Fp2.eql(CURVE.a, Fp2.ONE) ? (x) => x : (x) => Fp2.mul(CURVE.a, x);
  function acoord(title, n, banZero = false) {
    const min = banZero ? _1n4 : _0n4;
    aInRange("coordinate " + title, n, min, Fp2.ORDER);
    return n;
  }
  function aedpoint(other) {
    if (!(other instanceof Point))
      throw new Error("EdwardsPoint expected");
  }
  const _Point = class _Point {
    constructor(X, Y, Z, T) {
      __publicField(this, "X");
      __publicField(this, "Y");
      __publicField(this, "Z");
      __publicField(this, "T");
      this.X = acoord("x", X);
      this.Y = acoord("y", Y);
      this.Z = acoord("z", Z, true);
      this.T = acoord("t", T);
      Object.freeze(this);
    }
    static CURVE() {
      return CURVE;
    }
    /**
     * Create one extended Edwards point from affine coordinates.
     * Does NOT validate that the point is on-curve or torsion-free.
     * Use `.assertValidity()` on adversarial inputs.
     */
    static fromAffine(p) {
      if (p instanceof _Point)
        throw new Error("extended point not allowed");
      const { x, y } = p || {};
      acoord("x", x);
      acoord("y", y);
      return new _Point(x, y, Fp2.ONE, Fp2.mul(x, y));
    }
    // Uses algo from RFC8032 5.1.3.
    static fromBytes(bytes, zip215 = false) {
      const len = Fp2.BYTES;
      const { a, d } = CURVE;
      bytes = copyBytes2(abytes2(bytes, len, "point"));
      abool2(zip215, "zip215");
      const normed = copyBytes2(bytes);
      const lastByte = bytes[len - 1];
      normed[len - 1] = lastByte & ~128;
      const y = bytesToNumberLE(normed);
      const max = zip215 ? MASK : Fp2.ORDER;
      aInRange("point.y", y, _0n4, max);
      const y2 = Fp2.sqr(y);
      const u = Fp2.sub(y2, Fp2.ONE);
      const v = Fp2.sub(Fp2.mulN(d, y2), a);
      let { isValid, value: x } = uvRatio2(u, v);
      if (!isValid)
        throw new RangeError("bad point: invalid y coordinate");
      const isXOdd = isOdd(x);
      const isLastByteOdd = (lastByte & 128) !== 0;
      if (!zip215 && Fp2.is0(x) && isLastByteOdd)
        throw new RangeError("bad point: x=0 and x_0=1");
      if (isLastByteOdd !== isXOdd)
        x = Fp2.neg(x);
      return _Point.fromAffine({ x, y: zip215 ? Fp2.create(y) : y });
    }
    static fromHex(hex, zip215 = false) {
      return _Point.fromBytes(hexToBytes2(hex), zip215);
    }
    get x() {
      return this.toAffine().x;
    }
    get y() {
      return this.toAffine().y;
    }
    precompute(windowSize = 6, isLazy = true) {
      abool2(isLazy, "isLazy");
      wnaf.setWindowSize(this, windowSize);
      if (!isLazy)
        this.multiply(_2n2);
      return this;
    }
    // Useful in fromAffine() - not for fromBytes(), which always created valid points.
    assertValidity() {
      const p = this;
      const { a, d } = CURVE;
      if (p.is0())
        throw new RangeError("bad point: ZERO");
      const { X, Y, Z, T } = p;
      const X2 = Fp2.sqr(X);
      const Y2 = Fp2.sqr(Y);
      const Z2 = Fp2.sqr(Z);
      const Z4 = Fp2.sqr(Z2);
      const aX2 = Fp2.mul(X2, a);
      const left = Fp2.mul(Fp2.add(aX2, Y2), Z2);
      const right = Fp2.add(Z4, Fp2.mul(d, Fp2.mul(X2, Y2)));
      if (!Fp2.eql(left, right))
        throw new RangeError("bad point: equation left != right (1)");
      const XY = Fp2.mul(X, Y);
      const ZT = Fp2.mul(Z, T);
      if (!Fp2.eql(XY, ZT))
        throw new RangeError("bad point: equation left != right (2)");
    }
    // Compare one point to another.
    equals(other) {
      aedpoint(other);
      const { X: X1, Y: Y1, Z: Z1 } = this;
      const { X: X2, Y: Y2, Z: Z2 } = other;
      const X1Z2 = Fp2.mul(X1, Z2);
      const X2Z1 = Fp2.mul(X2, Z1);
      const Y1Z2 = Fp2.mul(Y1, Z2);
      const Y2Z1 = Fp2.mul(Y2, Z1);
      return Fp2.eql(X1Z2, X2Z1) && Fp2.eql(Y1Z2, Y2Z1);
    }
    is0() {
      return this.equals(_Point.ZERO);
    }
    negate() {
      return new _Point(Fp2.neg(this.X), this.Y, this.Z, Fp2.neg(this.T));
    }
    // Fast algo for doubling Extended Point.
    // https://hyperelliptic.org/EFD/g1p/auto-twisted-extended.html#doubling-dbl-2008-hwcd
    // Cost: 4M + 4S + 1*a + 6add + 1*2.
    double() {
      const { X: X1, Y: Y1, Z: Z1 } = this;
      const A = Fp2.sqr(X1);
      const B = Fp2.sqr(Y1);
      const C = Fp2.mul(Fp2.sqr(Z1), _2n2);
      const D = mulA(A);
      const x1y1 = Fp2.addN(X1, Y1);
      const E = Fp2.sub(Fp2.subN(Fp2.sqr(x1y1), A), B);
      const G = Fp2.addN(D, B);
      const F = Fp2.subN(G, C);
      const H = Fp2.subN(D, B);
      const X3 = Fp2.mul(E, F);
      const Y3 = Fp2.mul(G, H);
      const T3 = Fp2.mul(E, H);
      const Z3 = Fp2.mul(F, G);
      return new _Point(X3, Y3, Z3, T3);
    }
    // Fast algo for adding 2 Extended Points.
    // https://hyperelliptic.org/EFD/g1p/auto-twisted-extended.html#addition-add-2008-hwcd
    // Cost: 9M + 1*a + 1*d + 7add.
    add(other) {
      aedpoint(other);
      const { d } = CURVE;
      const { X: X1, Y: Y1, Z: Z1, T: T1 } = this;
      const { X: X2, Y: Y2, Z: Z2, T: T2 } = other;
      const A = Fp2.mul(X1, X2);
      const B = Fp2.mul(Y1, Y2);
      const C = Fp2.mul(Fp2.mulN(T1, d), T2);
      const D = Fp2.mul(Z1, Z2);
      const E = Fp2.sub(Fp2.subN(Fp2.mulN(Fp2.addN(X1, Y1), Fp2.addN(X2, Y2)), A), B);
      const F = Fp2.subN(D, C);
      const G = Fp2.addN(D, C);
      const H = Fp2.sub(B, mulA(A));
      const X3 = Fp2.mul(E, F);
      const Y3 = Fp2.mul(G, H);
      const T3 = Fp2.mul(E, H);
      const Z3 = Fp2.mul(F, G);
      return new _Point(X3, Y3, Z3, T3);
    }
    subtract(other) {
      aedpoint(other);
      return this.add(other.negate());
    }
    // Constant-time multiplication.
    multiply(scalar) {
      if (!Fn2.isValidNot0(scalar))
        throw new RangeError("invalid scalar: expected 1 <= sc < curve.n");
      const { p, f } = wnaf.mulSecret(this, scalar, cofactor, normalize);
      return normalize([p, f])[0];
    }
    // Non-constant-time multiplication. Uses double-and-add algorithm.
    // It's faster, but should only be used when you don't care about
    // an exposed private key e.g. sig verification.
    // Keeps the same subgroup-scalar contract: 0 is allowed for public-scalar callers, but
    // n and larger values are rejected instead of being reduced mod n to the identity point.
    multiplyUnsafe(scalar) {
      if (!Fn2.isValid(scalar))
        throw new RangeError("invalid scalar: expected 0 <= sc < curve.n");
      if (scalar === _0n4)
        return _Point.ZERO;
      if (this.is0() || scalar === _1n4)
        return this;
      return wnaf.mulUnsafe(this, scalar, normalize);
    }
    // Checks if point is of small order.
    // If you add something to small order point, you will have "dirty"
    // point with torsion component.
    // Clears cofactor and checks if the result is 0.
    isSmallOrder() {
      return this.clearCofactor().is0();
    }
    // Multiplies point by curve order and checks if the result is 0.
    // Returns `false` is the point is dirty.
    isTorsionFree() {
      return wnaf.mulUnsafe(this, CURVE.n).is0();
    }
    // Converts Extended point to default (x, y) coordinates.
    // Can accept precomputed Z^-1 - for example, from invertBatch.
    toAffine(invertedZ) {
      const p = this;
      let iz = invertedZ;
      if (iz != null && typeof iz !== "bigint")
        throw new TypeError('"invertedZ" expected bigint, got type=' + typeof iz);
      const { X, Y, Z } = p;
      const is0 = p.is0();
      if (iz == null)
        iz = is0 ? Fp2.create(_8n2) : Fp2.inv(Z);
      const x = Fp2.mul(X, iz);
      const y = Fp2.mul(Y, iz);
      const zz = Fp2.mul(Z, iz);
      if (is0)
        return { x: Fp2.ZERO, y: Fp2.ONE };
      if (!Fp2.eql(zz, Fp2.ONE))
        throw new Error("invZ was invalid");
      return { x, y };
    }
    clearCofactor() {
      if (cofactor === _1n4)
        return this;
      if (cofactor === _2n2)
        return this.double();
      if (cofactor === _4n3)
        return this.double().double();
      if (cofactor === _8n2)
        return this.double().double().double();
      return this.multiplyUnsafe(cofactor);
    }
    toBytes() {
      const { x, y } = this.toAffine();
      const bytes = Fp2.toBytes(y);
      bytes[bytes.length - 1] |= isOdd(x) ? 128 : 0;
      return bytes;
    }
    toHex() {
      return bytesToHex2(this.toBytes());
    }
    toString() {
      return `<Point ${this.is0() ? "ZERO" : this.toHex()}>`;
    }
  };
  __publicField(_Point, "BASE", new _Point(CURVE.Gx, CURVE.Gy, Fp2.ONE, Fp2.mul(CURVE.Gx, CURVE.Gy)));
  __publicField(_Point, "ZERO", new _Point(Fp2.ZERO, Fp2.ONE, Fp2.ONE, Fp2.ZERO));
  __publicField(_Point, "Fp", Fp2);
  __publicField(_Point, "Fn", Fn2);
  let Point = _Point;
  const normalize = (points) => normalizeZ(Point, points);
  const wnaf = new ScalarMultiplier(Point, randomBytes4);
  if (wnaf.bits >= 6)
    Point.BASE.precompute(6);
  Object.freeze(Point.prototype);
  Object.freeze(Point);
  return Point;
}
function eddsa(Point, cHash, eddsaOpts = {}) {
  validatePointCons(Point);
  if (typeof cHash !== "function")
    throw new Error('"hash" function param is required');
  const hash = cHash;
  const opts = eddsaOpts;
  validateObject(opts, {}, {
    adjustScalarBytes: "function",
    randomBytes: "function",
    domain: "function",
    prehash: "function",
    zip215: "boolean",
    mapToCurve: "function",
    toMontgomery: "function",
    toMontgomerySecret: "function"
  });
  const prehash = _getOwnOption(opts, "prehash");
  const { BASE, Fp: Fp2, Fn: Fn2 } = Point;
  if (!Fn2.isLE)
    throw new RangeError("eddsa: Fn must be little-endian");
  const outputLen = hash.outputLen;
  const expectedLen = 2 * Fp2.BYTES;
  if (outputLen !== void 0) {
    asafenumber(outputLen, "hash.outputLen");
    if (outputLen !== expectedLen)
      throw new Error(`hash.outputLen must be ${expectedLen}, got ${outputLen}`);
  }
  const randomBytes4 = _getOwnOption(opts, "randomBytes") ?? randomBytes2;
  const toMontgomery2 = _getOwnOption(opts, "toMontgomery");
  const toMontgomerySecret2 = _getOwnOption(opts, "toMontgomerySecret");
  const adjustScalarBytesOpt = _getOwnOption(opts, "adjustScalarBytes");
  const adjustScalarBytes2 = adjustScalarBytesOpt === void 0 ? (bytes) => bytes : adjustScalarBytesOpt;
  const domainOpt = _getOwnOption(opts, "domain");
  const domain = domainOpt === void 0 ? (data, ctx, phflag) => {
    abool2(phflag, "phflag");
    if (ctx.length || phflag)
      throw new Error("Contexts/pre-hash are not supported");
    return data;
  } : domainOpt;
  function modN_LE(hash2) {
    return Fn2.create(bytesToNumberLE(hash2));
  }
  function getPrivateScalar(key) {
    const len = lengths.secretKey;
    abytes2(key, lengths.secretKey, "secretKey");
    const hashed = abytes2(hash(key), 2 * len, "hashedSecretKey");
    const head = adjustScalarBytes2(hashed.slice(0, len));
    const prefix = hashed.slice(len, 2 * len);
    const scalar = modN_LE(head);
    return { head, prefix, scalar };
  }
  function getExtendedPublicKey(secretKey) {
    const { head, prefix, scalar } = getPrivateScalar(secretKey);
    const point = BASE.multiply(scalar);
    const pointBytes = point.toBytes();
    return { head, prefix, scalar, point, pointBytes };
  }
  function getPublicKey(secretKey) {
    return getExtendedPublicKey(secretKey).pointBytes;
  }
  function hashDomainToScalar(context = Uint8Array.of(), ...msgs) {
    const msg = concatBytes2(...msgs);
    return modN_LE(hash(domain(msg, abytes2(context, void 0, "context"), !!prehash)));
  }
  function sign(msg, secretKey, options = {}) {
    validateObject(options, {}, {}, "options");
    msg = copyBytes2(abytes2(msg, void 0, "message"));
    let context = _getOwnOption(options, "context");
    if (context !== void 0)
      context = copyBytes2(abytes2(context, void 0, "context"));
    if (prehash)
      msg = prehash(msg);
    const { prefix, scalar, pointBytes } = getExtendedPublicKey(secretKey);
    const r = hashDomainToScalar(context, prefix, msg);
    const R = BASE.multiply(r).toBytes();
    const k = hashDomainToScalar(context, R, pointBytes, msg);
    const s = Fn2.create(r + k * scalar);
    if (!Fn2.isValid(s))
      throw new Error("sign failed: invalid s");
    const rs = concatBytes2(R, Fn2.toBytes(s));
    return abytes2(rs, lengths.signature, "result");
  }
  const verifyOpts = {
    zip215: _getOwnOption(opts, "zip215")
  };
  function verify(sig, msg, publicKey, options = verifyOpts) {
    validateObject(options);
    const context = _getOwnOption(options, "context");
    const zip215Option = _getOwnOption(options, "zip215");
    const zip215 = zip215Option === void 0 ? !!verifyOpts.zip215 : zip215Option;
    const len = lengths.signature;
    sig = copyBytes2(abytes2(sig, len, "signature"));
    msg = abytes2(msg, void 0, "message");
    publicKey = copyBytes2(abytes2(publicKey, lengths.publicKey, "publicKey"));
    if (zip215 !== void 0)
      abool2(zip215, "zip215");
    domain(Uint8Array.of(), context === void 0 ? Uint8Array.of() : abytes2(context, void 0, "context"), !!prehash);
    if (prehash)
      msg = prehash(msg);
    const mid = len / 2;
    const r = sig.subarray(0, mid);
    const s = bytesToNumberLE(sig.subarray(mid, len));
    let A, R, SB;
    try {
      A = Point.fromBytes(publicKey, zip215);
      R = Point.fromBytes(r, zip215);
      SB = BASE.multiplyUnsafe(s);
    } catch (error) {
      return false;
    }
    if (!zip215 && A.isSmallOrder())
      return false;
    const k = hashDomainToScalar(context, r, publicKey, msg);
    const RkA = R.add(A.multiplyUnsafe(k));
    return RkA.subtract(SB).clearCofactor().is0();
  }
  const _size = Fp2.BYTES;
  const lengths = {
    secretKey: _size,
    publicKey: _size,
    signature: 2 * _size,
    seed: _size
  };
  function randomSecretKey(seed) {
    seed = seed === void 0 ? randomBytes4(lengths.seed) : seed;
    return abytes2(seed, lengths.seed, "seed");
  }
  function isValidSecretKey(key) {
    return isBytes2(key) && key.length === lengths.secretKey;
  }
  function isValidPublicKey(key, zip215) {
    if (zip215 !== void 0)
      abool2(zip215, "zip215");
    try {
      return !!Point.fromBytes(key, zip215 === void 0 ? verifyOpts.zip215 : zip215);
    } catch (error) {
      return false;
    }
  }
  const utils = {
    getExtendedPublicKey,
    randomSecretKey,
    isValidSecretKey,
    isValidPublicKey,
    /** Converts an Edwards public key to a companion Montgomery public key. */
    toMontgomery(publicKey) {
      if (toMontgomery2 === void 0)
        throw new Error("Montgomery conversion is not supported for this curve");
      return toMontgomery2(Point.fromBytes(publicKey));
    },
    toMontgomerySecret(secretKey) {
      if (toMontgomerySecret2 === void 0)
        throw new Error("Montgomery conversion is not supported for this curve");
      return toMontgomerySecret2(secretKey);
    }
  };
  Object.freeze(lengths);
  Object.freeze(utils);
  return Object.freeze({
    keygen: createKeygen(randomSecretKey, getPublicKey),
    getPublicKey,
    sign,
    verify,
    utils,
    Point,
    lengths
  });
}
var _0n4, _1n4, _2n2, _4n3, _8n2, PrimeEdwardsPoint;
var init_edwards = __esm({
  "../dl/node_modules/@noble/curves/abstract/edwards.js"() {
    init_utils2();
    init_curve();
    init_modular();
    /*! noble-curves - MIT License (c) 2022 Paul Miller (paulmillr.com) */
    _0n4 = /* @__PURE__ */ BigInt(0);
    _1n4 = /* @__PURE__ */ BigInt(1);
    _2n2 = /* @__PURE__ */ BigInt(2);
    _4n3 = /* @__PURE__ */ BigInt(4);
    _8n2 = /* @__PURE__ */ BigInt(8);
    PrimeEdwardsPoint = class {
      /**
       * Wrap one internal Edwards representative directly.
       * This is not a canonical encoding boundary: alternate Edwards
       * representatives may still describe the same abstract wrapper element.
       */
      constructor(ep) {
        __publicField(this, "ep");
        this.ep = ep;
      }
      // Static methods that must be implemented by subclasses
      static fromBytes(_bytes) {
        notImplemented();
      }
      static fromHex(_hex) {
        notImplemented();
      }
      get x() {
        return this.toAffine().x;
      }
      get y() {
        return this.toAffine().y;
      }
      // Common implementations
      clearCofactor() {
        return this;
      }
      assertValidity() {
        this.ep.assertValidity();
        if (this.is0())
          throw new RangeError("bad point: ZERO");
        const Point = this.constructor;
        let decoded;
        try {
          decoded = Point.fromBytes(this.toBytes());
        } catch {
          throw new RangeError("bad point: not in 2E subgroup");
        }
        if (!this.equals(decoded))
          throw new RangeError("bad point: not in 2E subgroup");
      }
      /**
       * Return affine coordinates of the current internal Edwards representative.
       * This is a convenience helper, not a canonical Ristretto/Decaf encoding.
       * Equal abstract elements may expose different `x` / `y`; use
       * `toBytes()` / `fromBytes()` for canonical roundtrips.
       */
      toAffine(invertedZ) {
        return this.ep.toAffine(invertedZ);
      }
      toHex() {
        return bytesToHex2(this.toBytes());
      }
      toString() {
        return this.toHex();
      }
      isTorsionFree() {
        return true;
      }
      isSmallOrder() {
        return this.is0();
      }
      add(other) {
        this.assertSame(other);
        return this.init(this.ep.add(other.ep));
      }
      subtract(other) {
        this.assertSame(other);
        return this.init(this.ep.subtract(other.ep));
      }
      multiply(scalar) {
        return this.init(this.ep.multiply(scalar));
      }
      multiplyUnsafe(scalar) {
        return this.init(this.ep.multiplyUnsafe(scalar));
      }
      double() {
        return this.init(this.ep.double());
      }
      negate() {
        return this.init(this.ep.negate());
      }
      precompute(windowSize, isLazy) {
        this.ep.precompute(windowSize, isLazy);
        return this;
      }
    };
    __publicField(PrimeEdwardsPoint, "BASE");
    __publicField(PrimeEdwardsPoint, "ZERO");
    __publicField(PrimeEdwardsPoint, "Fp");
    __publicField(PrimeEdwardsPoint, "Fn");
  }
});

// ../dl/node_modules/@noble/curves/abstract/fft.js
function checkU32(n, title = "n") {
  if (typeof n !== "number")
    throw new TypeError(`wrong u32 integer "${title}": expected number, got type=${typeof n}`);
  if (!Number.isSafeInteger(n) || n < 0 || n > 4294967295)
    throw new RangeError(`wrong u32 integer "${title}": expected 0..4294967295, got ${n}`);
  return n;
}
function isPowerOfTwo(x) {
  checkU32(x, "x");
  return (x & x - 1) === 0 && x !== 0;
}
function nextPowerOfTwo(n) {
  checkU32(n);
  if (n <= 1)
    return 1;
  if (n > 2147483648)
    throw new RangeError("nextPowerOfTwo overflow: result does not fit u32");
  return 1 << log2(n - 1) + 1 >>> 0;
}
function log2(n) {
  checkU32(n);
  return 31 - Math.clz32(n);
}
function poly(field, roots, create, fft, length) {
  validateField(field);
  const F = field;
  const _create = create || ((len, elm) => new Array(len).fill(elm ?? F.ZERO));
  const isPoly = (x) => {
    if (Array.isArray(x))
      return true;
    if (!ArrayBuffer.isView(x))
      return false;
    const v = x;
    return typeof v.length === "number" && typeof v.slice === "function" && typeof v[Symbol.iterator] === "function";
  };
  const checkPoly = (title, value) => {
    if (!isPoly(value))
      throw new TypeError(`"${title}" expected polynomial, got type=${typeof value}`);
  };
  const checkLength = (a, b) => {
    checkPoly("a", a);
    const L = a.length;
    if (b !== void 0) {
      checkPoly("b", b);
      if (b.length !== L)
        throw new Error(`poly: mismatched lengths ${L} vs ${b.length}`);
    }
    if (length !== void 0 && L !== length)
      throw new Error(`poly: expected fixed length ${length}, got ${L}`);
    return L;
  };
  function findOmegaIndex(x, n, brp = false, weights) {
    abool2(brp, "brp");
    if (!isPowerOfTwo(n))
      throw new Error("poly.lagrange: expected power of two length, got " + n);
    const omega = weights || (brp ? roots.brp(log2(n)) : roots.roots(log2(n)));
    for (let i = 0; i < n; i++)
      if (F.eql(x, omega[i]))
        return i;
    return -1;
  }
  return {
    roots,
    create: _create,
    length,
    extend: (a, len) => {
      checkLength(a);
      anumber2(len, "len");
      const out = _create(len, F.ZERO);
      for (let i = 0; i < Math.min(a.length, len); i++)
        out[i] = a[i];
      return out;
    },
    degree: (a) => {
      checkLength(a);
      for (let i = a.length - 1; i >= 0; i--)
        if (!F.is0(a[i]))
          return i;
      return -1;
    },
    add: (a, b) => {
      const len = checkLength(a, b);
      const out = _create(len);
      for (let i = 0; i < len; i++)
        out[i] = F.add(a[i], b[i]);
      return out;
    },
    sub: (a, b) => {
      const len = checkLength(a, b);
      const out = _create(len);
      for (let i = 0; i < len; i++)
        out[i] = F.sub(a[i], b[i]);
      return out;
    },
    dot: (a, b) => {
      const len = checkLength(a, b);
      const out = _create(len);
      for (let i = 0; i < len; i++)
        out[i] = F.mul(a[i], b[i]);
      return out;
    },
    mul: (a, b) => {
      if (isPoly(b)) {
        const len = checkLength(a, b);
        if (fft) {
          const A = fft.direct(a, false, true);
          const B = fft.direct(b, false, true);
          for (let i = 0; i < A.length; i++)
            A[i] = F.mul(A[i], B[i]);
          return fft.inverse(A, true, false);
        } else {
          const res = _create(len);
          for (let i = 0; i < len; i++) {
            for (let j = 0; j < len; j++) {
              const k = (i + j) % len;
              res[k] = F.add(res[k], F.mul(a[i], b[j]));
            }
          }
          return res;
        }
      } else {
        const out = _create(checkLength(a));
        for (let i = 0; i < out.length; i++)
          out[i] = F.mul(a[i], b);
        return out;
      }
    },
    convolve(a, b) {
      checkPoly("a", a);
      checkPoly("b", b);
      const len = nextPowerOfTwo(a.length + b.length - 1);
      return this.mul(this.extend(a, len), this.extend(b, len));
    },
    shift(p, factor) {
      checkPoly("p", p);
      const out = _create(p.length);
      if (length !== void 0 && p.length !== length)
        throw new Error(`poly: expected fixed length ${length}, got ${p.length}`);
      if (!p.length)
        return out;
      out[0] = p[0];
      for (let i = 1, power = F.ONE; i < p.length; i++) {
        power = F.mul(power, factor);
        out[i] = F.mul(p[i], power);
      }
      return out;
    },
    clone: (a) => {
      checkLength(a);
      const out = _create(a.length);
      for (let i = 0; i < a.length; i++)
        out[i] = a[i];
      return out;
    },
    eval: (a, basis) => {
      checkLength(a, basis);
      let acc = F.ZERO;
      for (let i = 0; i < a.length; i++)
        acc = F.add(acc, F.mul(a[i], basis[i]));
      return acc;
    },
    monomial: {
      basis: (x, n) => {
        anumber2(n, "n");
        const out = _create(n);
        let pow3 = F.ONE;
        for (let i = 0; i < n; i++) {
          out[i] = pow3;
          pow3 = F.mul(pow3, x);
        }
        return out;
      },
      eval: (a, x) => {
        checkLength(a);
        let acc = F.ZERO;
        for (let i = a.length - 1; i >= 0; i--)
          acc = F.add(F.mul(acc, x), a[i]);
        return acc;
      }
    },
    lagrange: {
      basis: (x, n, brp = false, weights) => {
        abool2(brp, "brp");
        if (!isPowerOfTwo(n))
          throw new Error("poly.lagrange: expected power of two length, got " + n);
        const bits = log2(n);
        const cache = weights || (brp ? roots.brp(bits) : roots.roots(bits));
        const out = _create(n);
        const idx = findOmegaIndex(x, n, brp, weights);
        if (idx !== -1) {
          out[idx] = F.ONE;
          return out;
        }
        const tm = F.pow(x, BigInt(n));
        const c = F.mul(F.sub(tm, F.ONE), F.inv(BigInt(n)));
        const denom = _create(n);
        for (let i = 0; i < n; i++)
          denom[i] = F.sub(x, cache[i]);
        const inv = F.invertBatch(denom);
        for (let i = 0; i < n; i++)
          out[i] = F.mul(c, F.mul(cache[i], inv[i]));
        return out;
      },
      eval(a, x, brp = false) {
        checkLength(a);
        const idx = findOmegaIndex(x, a.length, brp);
        if (idx !== -1)
          return a[idx];
        const L = this.basis(x, a.length, brp);
        let acc = F.ZERO;
        for (let i = 0; i < a.length; i++)
          if (!F.is0(a[i]))
            acc = F.add(acc, F.mul(a[i], L[i]));
        return acc;
      }
    },
    vanishing(roots2) {
      checkPoly("roots", roots2);
      if (length !== void 0 && roots2.length !== length)
        throw new Error(`poly: expected fixed length ${length}, got ${roots2.length}`);
      const out = _create(roots2.length + 1, F.ZERO);
      out[0] = F.ONE;
      for (const r of roots2) {
        const neg = F.neg(r);
        for (let j = out.length - 1; j > 0; j--)
          out[j] = F.add(F.mul(out[j], neg), out[j - 1]);
        out[0] = F.mul(out[0], neg);
      }
      return out;
    }
  };
}
var init_fft = __esm({
  "../dl/node_modules/@noble/curves/abstract/fft.js"() {
    init_utils2();
    init_modular();
  }
});

// ../dl/node_modules/@noble/curves/abstract/hash-to-curve.js
function i2osp(value, length) {
  asafenumber(value);
  asafenumber(length);
  if (length < 0 || length > 4)
    throw new Error("invalid I2OSP length: " + length);
  if (value < 0 || value > 2 ** (8 * length) - 1)
    throw new Error("invalid I2OSP input: " + value);
  const res = Array.from({ length }).fill(0);
  for (let i = length - 1; i >= 0; i--) {
    res[i] = value & 255;
    value >>>= 8;
  }
  return new Uint8Array(res);
}
function strxor(a, b) {
  const arr = new Uint8Array(a.length);
  for (let i = 0; i < a.length; i++) {
    arr[i] = a[i] ^ b[i];
  }
  return arr;
}
function normDST(DST, allowEmptyDST) {
  if (!isBytes2(DST) && typeof DST !== "string")
    throw new TypeError("DST must be Uint8Array or ascii string");
  const dst = typeof DST === "string" ? asciiToBytes(DST) : DST;
  if (dst.length === 0 && !allowEmptyDST)
    throw new Error("DST must be non-empty");
  return dst;
}
function expand_message_xmd(msg, DST, lenInBytes, H, allowEmptyDST = false) {
  abytes2(msg);
  anumber2(lenInBytes, "lenInBytes");
  abool2(allowEmptyDST, "allowEmptyDST");
  if (typeof H !== "function")
    throw new Error("expand_message_xmd: expected hash function");
  asafenumber(H.outputLen, "hash.outputLen");
  asafenumber(H.blockLen, "hash.blockLen");
  DST = normDST(DST, allowEmptyDST);
  if (DST.length > 255)
    DST = H(concatBytes2(asciiToBytes("H2C-OVERSIZE-DST-"), DST));
  const { outputLen: b_in_bytes, blockLen: r_in_bytes } = H;
  const ell = Math.ceil(lenInBytes / b_in_bytes);
  if (lenInBytes > 65535 || ell > 255)
    throw new RangeError("expand_message_xmd: invalid lenInBytes");
  const DST_prime = concatBytes2(DST, i2osp(DST.length, 1));
  const Z_pad = new Uint8Array(r_in_bytes);
  const l_i_b_str = i2osp(lenInBytes, 2);
  const b = new Array(ell);
  const b_0 = H(concatBytes2(Z_pad, msg, l_i_b_str, i2osp(0, 1), DST_prime));
  b[0] = H(concatBytes2(b_0, i2osp(1, 1), DST_prime));
  for (let i = 1; i < ell; i++) {
    const args = [strxor(b_0, b[i - 1]), i2osp(i + 1, 1), DST_prime];
    b[i] = H(concatBytes2(...args));
  }
  const pseudo_random_bytes = concatBytes2(...b);
  return pseudo_random_bytes.slice(0, lenInBytes);
}
function expand_message_xof(msg, DST, lenInBytes, k, H, allowEmptyDST = false) {
  abytes2(msg);
  anumber2(lenInBytes, "lenInBytes");
  anumber2(k, "k");
  abool2(allowEmptyDST, "allowEmptyDST");
  if (typeof H !== "function")
    throw new Error("expand_message_xof: expected XOF function");
  if (typeof H.create !== "function")
    throw new Error("expand_message_xof: expected XOF create");
  DST = normDST(DST, allowEmptyDST);
  if (lenInBytes > 65535)
    throw new RangeError("expand_message_xof: invalid lenInBytes");
  if (DST.length > 255) {
    const dkLen = Math.ceil(2 * k / 8);
    DST = H.create({ dkLen }).update(asciiToBytes("H2C-OVERSIZE-DST-")).update(DST).digest();
  }
  if (DST.length > 255)
    throw new Error("expand_message_xof: invalid DST");
  return H.create({ dkLen: lenInBytes }).update(msg).update(i2osp(lenInBytes, 2)).update(DST).update(i2osp(DST.length, 1)).digest();
}
function hash_to_field(msg, count, options) {
  validateObject(options, {
    p: "bigint",
    m: "number",
    k: "number",
    hash: "function"
  }, { allowEmptyDST: "boolean" });
  const o = options;
  const p = _getOwnOption(o, "p");
  const k = _getOwnOption(o, "k");
  const m = _getOwnOption(o, "m");
  const hash = _getOwnOption(o, "hash");
  const expand = _getOwnOption(o, "expand");
  const DST = _getOwnOption(o, "DST");
  const allowEmptyDST = _getOwnOption(o, "allowEmptyDST");
  asafenumber(hash.outputLen, "valid hash");
  abytes2(msg);
  anumber2(count, "count");
  anumber2(m, "m");
  anumber2(k, "k");
  if (p <= BigInt(1))
    throw new Error("hash_to_field: expected valid field characteristic");
  if (count < 1)
    throw new RangeError("hash_to_field: expected count >= 1");
  if (m < 1)
    throw new RangeError("hash_to_field: expected m >= 1");
  const log2p = p.toString(2).length;
  const L = Math.ceil((log2p + k) / 8);
  const len_in_bytes = count * m * L;
  let prb;
  if (expand === "xmd") {
    prb = expand_message_xmd(msg, DST, len_in_bytes, hash, allowEmptyDST);
  } else if (expand === "xof") {
    prb = expand_message_xof(msg, DST, len_in_bytes, k, hash, allowEmptyDST);
  } else if (expand === "_internal_pass") {
    prb = msg;
  } else {
    throw new Error('expand must be "xmd" or "xof"');
  }
  const u = new Array(count);
  for (let i = 0; i < count; i++) {
    const e = new Array(m);
    for (let j = 0; j < m; j++) {
      const elm_offset = L * (j + i * m);
      const tv = prb.subarray(elm_offset, elm_offset + L);
      e[j] = mod(os2ip(tv), p);
    }
    u[i] = e;
  }
  return u;
}
function _getDST(fallback, options) {
  if (options === void 0)
    return fallback;
  aobject2(options, "options");
  const dst = _getOwnOption(options, "DST");
  return dst === void 0 ? fallback : dst;
}
function _getAllowEmptyDST(options) {
  return options === void 0 ? void 0 : _getOwnOption(options, "allowEmptyDST");
}
function createHasher(Point, mapToCurve, defaults) {
  if (typeof mapToCurve !== "function")
    throw new Error("mapToCurve() must be defined");
  validateObject(defaults, {}, { allowEmptyDST: "boolean" });
  const copyDST = (dst) => isBytes2(dst) ? copyBytes2(dst) : dst;
  const snapshot = (src) => Object.freeze({
    ...src,
    DST: copyDST(_getOwnOption(src, "DST")),
    ..._getOwnOption(src, "encodeDST") === void 0 ? {} : { encodeDST: copyDST(_getOwnOption(src, "encodeDST")) }
  });
  const safeDefaults = snapshot(defaults);
  const dstOverride = (fallback, options) => {
    const DST = _getDST(fallback, options);
    const allowEmptyDST = _getAllowEmptyDST(options);
    return {
      DST,
      ...allowEmptyDST !== void 0 && { allowEmptyDST }
    };
  };
  function map(num) {
    return Point.fromAffine(mapToCurve(num));
  }
  function clear(initial) {
    const P = initial.clearCofactor();
    if (P.equals(Point.ZERO))
      return Point.ZERO;
    P.assertValidity();
    return P;
  }
  return Object.freeze({
    get defaults() {
      return snapshot(safeDefaults);
    },
    Point,
    hashToCurve(msg, options) {
      const opts = { ...safeDefaults, ...dstOverride(safeDefaults.DST, options) };
      const u = hash_to_field(msg, 2, opts);
      const u0 = map(u[0]);
      const u1 = map(u[1]);
      return clear(u0.add(u1));
    },
    encodeToCurve(msg, options) {
      const encodeDST = _getOwnOption(safeDefaults, "encodeDST");
      const opts = {
        ...safeDefaults,
        ...dstOverride(encodeDST === void 0 ? safeDefaults.DST : encodeDST, options)
      };
      const u = hash_to_field(msg, 1, opts);
      const u0 = map(u[0]);
      return clear(u0);
    },
    /** See {@link H2CHasher} */
    mapToCurve(scalars) {
      const m = safeDefaults.m;
      if (m === 1) {
        if (typeof scalars !== "bigint")
          throw new Error("expected bigint (m=1)");
        return clear(map([scalars]));
      }
      if (!Array.isArray(scalars))
        throw new Error("expected array of bigints");
      if (scalars.length !== m)
        throw new Error(`expected array of ${m} bigints`);
      for (const i of scalars)
        if (typeof i !== "bigint")
          throw new Error("expected array of bigints");
      return clear(map(scalars));
    },
    // hash_to_scalar can produce 0: https://www.rfc-editor.org/errata/eid8393
    // RFC 9380, draft-irtf-cfrg-bbs-signatures-08. Default scalar DST is the shared generic
    // `HashToScalar-` prefix above unless the caller overrides it per invocation.
    hashToScalar(msg, options) {
      const N = Point.Fn.ORDER;
      const opts = { ...safeDefaults, ...dstOverride(_DST_scalar, options), p: N, m: 1 };
      return hash_to_field(msg, 1, opts)[0][0];
    }
  });
}
var os2ip, _DST_scalar;
var init_hash_to_curve = __esm({
  "../dl/node_modules/@noble/curves/abstract/hash-to-curve.js"() {
    init_utils2();
    init_modular();
    os2ip = bytesToNumberBE;
    _DST_scalar = "HashToScalar-";
  }
});

// ../dl/node_modules/@noble/curves/abstract/frost.js
function createFROST(opts) {
  validateObject(opts, {
    name: "string",
    hash: "function"
  }, {
    hashToScalar: "function",
    validatePoint: "function",
    parsePublicKey: "function",
    adjustScalar: "function",
    adjustPoint: "function",
    challenge: "function",
    adjustNonces: "function",
    adjustSecret: "function",
    adjustPublic: "function",
    adjustGroupCommitmentShare: "function",
    adjustTx: "object",
    adjustDKG: "function"
  });
  const own = (k) => _getOwnOption(opts, k);
  const Point = own("Point");
  validatePointCons(Point);
  const validatePoint = own("validatePoint");
  const parsePublicKey = own("parsePublicKey");
  const adjustScalar = own("adjustScalar");
  const adjustPointHook = own("adjustPoint");
  const challenge = own("challenge");
  const adjustNonces = own("adjustNonces");
  const adjustSecret = own("adjustSecret");
  const adjustPublic = own("adjustPublic");
  const adjustGroupCommitmentShare = own("adjustGroupCommitmentShare");
  const adjustDKG = own("adjustDKG");
  const FnOpt = own("Fn");
  const Fn2 = FnOpt === void 0 ? Point.Fn : FnOpt;
  const adjustTxOpt = own("adjustTx");
  const adjustTx = adjustTxOpt === void 0 ? void 0 : {
    encode: _getOwnOption(adjustTxOpt, "encode"),
    decode: _getOwnOption(adjustTxOpt, "decode")
  };
  if (adjustTx)
    validateObject(adjustTx, { encode: "function", decode: "function" });
  const hashBytes = opts.hash;
  const hashToScalarOpt = own("hashToScalar");
  const hashToScalar = hashToScalarOpt === void 0 ? (msg, opts2 = { DST: new Uint8Array() }) => {
    const t = hashBytes(concatBytes2(opts2.DST, msg));
    return Fn2.create(Fn2.isLE ? bytesToNumberLE(t) : bytesToNumberBE(t));
  } : hashToScalarOpt;
  const prefix = (k, suffix) => {
    const v = own(k);
    return utf8ToBytes(v !== void 0 ? v : opts.name + suffix);
  };
  const H1Prefix = prefix("H1", "rho");
  const H2Prefix = prefix("H2", "chal");
  const H3Prefix = prefix("H3", "nonce");
  const H4Prefix = prefix("H4", "msg");
  const H5Prefix = prefix("H5", "com");
  const HDKGPrefix = prefix("HDKG", "dkg");
  const HIDPrefix = prefix("HID", "id");
  const H1 = (msg) => hashToScalar(msg, { DST: H1Prefix });
  const H2 = (msg) => hashToScalar(msg, { DST: H2Prefix });
  const H3 = (msg) => hashToScalar(msg, { DST: H3Prefix });
  const H4 = (msg) => hashBytes(concatBytes2(H4Prefix, msg));
  const H5 = (msg) => hashBytes(concatBytes2(H5Prefix, msg));
  const HDKG = (msg) => hashToScalar(msg, { DST: HDKGPrefix });
  const HID = (msg) => hashToScalar(msg, { DST: HIDPrefix });
  const randomScalar = (rng = randomBytes2) => {
    if (typeof rng !== "function")
      throw new TypeError('"rng" expected function, got type=' + typeof rng);
    const t = mapHashToField(rng(getMinHashLength(Fn2.ORDER)), Fn2.ORDER, Fn2.isLE);
    return Fn2.isLE ? bytesToNumberLE(t) : bytesToNumberBE(t);
  };
  const serializePoint = (p) => {
    if (p.is0())
      throw new RangeError("bad point: ZERO");
    return p.toBytes();
  };
  const pointLength = serializePoint(Point.BASE).length;
  const validatePublicPoint = (p) => {
    p.assertValidity();
    if (p.is0())
      throw new Error("invalid point: identity");
    if (!p.isTorsionFree())
      throw new RangeError("bad point: not in prime-order subgroup");
    if (validatePoint)
      validatePoint(p);
    return p;
  };
  const parsePoint = (bytes) => validatePublicPoint(Point.fromBytes(abytes2(bytes, pointLength, "point")));
  const parseScalar = (bytes) => {
    const n = Fn2.fromBytes(abytes2(bytes, Fn2.BYTES, "scalar"));
    if (!equalBytes(Fn2.toBytes(n), bytes))
      throw new RangeError("invalid scalar encoding");
    return n;
  };
  const parseShare = (bytes) => {
    try {
      return parseScalar(bytes);
    } catch {
      return void 0;
    }
  };
  const copyCommitmentList = (list) => list.map(({ identifier, hiding, binding }) => ({
    identifier,
    hiding: copyBytes2(hiding),
    binding: copyBytes2(binding)
  }));
  const nonceCommitments = (identifier, nonces) => ({
    identifier,
    hiding: serializePoint(Point.BASE.multiply(Fn2.fromBytes(nonces.hiding))),
    binding: serializePoint(Point.BASE.multiply(Fn2.fromBytes(nonces.binding)))
  });
  const adjustPoint = adjustPointHook === void 0 ? (n) => n : adjustPointHook;
  const validateIdentifier = (n) => {
    if (!Fn2.isValid(n) || Fn2.is0(n))
      throw new Error("Invalid identifier " + n);
    return n;
  };
  const serializeIdentifier = (id) => bytesToHex2(Fn2.toBytes(validateIdentifier(id)));
  const parseIdentifier = (id, title = "identifier") => {
    astring(id, title);
    const n = validateIdentifier(Fn2.fromBytes(hexToBytes2(id)));
    if (serializeIdentifier(n) !== id)
      throw new Error("expected canonical identifier hex");
    return n;
  };
  const copyRound1Package = (p) => ({
    identifier: serializeIdentifier(parseIdentifier(p.identifier)),
    commitment: p.commitment.map((c) => copyBytes2(c)),
    proofOfKnowledge: copyBytes2(p.proofOfKnowledge)
  });
  const canonicalRound1Packages = (packages) => {
    const snapshot = packages.map(copyRound1Package);
    snapshot.sort((a, b) => {
      const ai = parseIdentifier(a.identifier);
      const bi = parseIdentifier(b.identifier);
      return ai < bi ? -1 : ai > bi ? 1 : 0;
    });
    return snapshot;
  };
  const equalRound1Transcripts = (a, b) => {
    if (a.length !== b.length)
      return false;
    for (let i = 0; i < a.length; i++) {
      const p = a[i];
      const q = b[i];
      if (p.identifier !== q.identifier || p.commitment.length !== q.commitment.length)
        return false;
      for (let j = 0; j < p.commitment.length; j++) {
        if (!equalBytes(p.commitment[j], q.commitment[j]))
          return false;
      }
      if (!equalBytes(p.proofOfKnowledge, q.proofOfKnowledge))
        return false;
    }
    return true;
  };
  const Signature = {
    // RFC 9591 Appendix A encodes signatures canonically as
    // SerializeElement(R) || SerializeScalar(z).
    encode: (R, z) => {
      let res = concatBytes2(serializePoint(R), Fn2.toBytes(z));
      if (adjustTx)
        res = adjustTx.encode(res);
      return res;
    },
    decode: (sig) => {
      if (adjustTx)
        sig = adjustTx.decode(sig);
      const R = parsePoint(sig.subarray(0, -Fn2.BYTES));
      const z = parseScalar(sig.subarray(-Fn2.BYTES));
      return { R, z };
    }
  };
  const genPointScalarPair = (rng = randomBytes2) => {
    let n = randomScalar(rng);
    if (adjustScalar)
      n = adjustScalar(n);
    let p = Point.BASE.multiply(n);
    return { scalar: n, point: p };
  };
  const nrErr = "roots are unavailable in FROST polynomial mode";
  const noRoots = {
    info: { G: Fn2.ZERO, oddFactor: Fn2.ZERO, powerOfTwo: 0 },
    roots() {
      throw new Error(nrErr);
    },
    brp() {
      throw new Error(nrErr);
    },
    inverse() {
      throw new Error(nrErr);
    },
    omega() {
      throw new Error(nrErr);
    },
    clear() {
    }
  };
  const Poly = poly(Fn2, noRoots);
  const msm = (points, scalars) => mulAddUnsafe(Point, points, scalars);
  const polynomialEvaluate = (x, coeffs) => {
    if (!coeffs.length)
      throw new Error("empty coefficients");
    return Poly.monomial.eval(coeffs, x);
  };
  const deriveInterpolatingValue = (L, xi) => {
    const err = "invalid parameters";
    if (!L.some((x) => Fn2.eql(x, xi)))
      throw new Error(err);
    const Lset = new Set(L);
    if (Lset.size !== L.length)
      throw new Error(err);
    if (!Lset.has(xi))
      throw new Error(err);
    let num = Fn2.ONE;
    let den = Fn2.ONE;
    for (const x of L) {
      if (Fn2.eql(x, xi))
        continue;
      num = Fn2.mul(num, x);
      den = Fn2.mul(den, Fn2.sub(x, xi));
    }
    return Fn2.div(num, den);
  };
  const evalutateVSS = (identifier, commitment) => {
    const monomial = Poly.monomial.basis(identifier, commitment.length);
    return msm(commitment, monomial);
  };
  const generateSecretPolynomial = (signers, secret, coeffs, rng = randomBytes2) => {
    validateSigners(signers);
    if (secret !== void 0)
      abytes2(secret, Fn2.BYTES, "secret");
    if (coeffs !== void 0)
      aarray(coeffs, "coeffs");
    if (typeof rng !== "function")
      throw new TypeError('"rng" expected function, got type=' + typeof rng);
    const secretScalar = secret === void 0 ? randomScalar(rng) : Fn2.fromBytes(secret);
    if (!coeffs) {
      coeffs = [];
      for (let i = 0; i < signers.min - 1; i++)
        coeffs.push(randomScalar(rng));
    }
    if (coeffs.length !== signers.min - 1)
      throw new Error("wrong coefficients length");
    const coefficients = [secretScalar, ...coeffs];
    const commitment = coefficients.map((i) => Point.BASE.multiply(i));
    return { coefficients, commitment, secret: secretScalar };
  };
  const ProofOfKnowledge = {
    challenge: (id, verKey, R) => HDKG(concatBytes2(Fn2.toBytes(id), serializePoint(verKey), serializePoint(R))),
    compute(id, coefficents, commitments, rng = randomBytes2) {
      if (coefficents.length < 1)
        throw new Error("coefficients should have at least one element");
      const { point: R, scalar: k } = genPointScalarPair(rng);
      const verKey = commitments[0];
      const c = this.challenge(id, verKey, R);
      const mu = Fn2.add(k, Fn2.mul(coefficents[0], c));
      return Signature.encode(R, mu);
    },
    validate(id, commitment, proof) {
      if (commitment.length < 1)
        throw new Error("commitment should have at least one element");
      const { R, z } = Signature.decode(proof);
      const phi = parsePoint(commitment[0]);
      const c = this.challenge(id, phi, R);
      if (!R.equals(Point.BASE.multiplyUnsafe(z).subtract(phi.multiplyUnsafe(c))))
        throw new Error("invalid proof of knowledge");
    }
  };
  const Basic = {
    challenge: (R, PK, msg) => {
      if (challenge)
        return challenge(R, PK, msg);
      return H2(concatBytes2(serializePoint(R), serializePoint(PK), msg));
    },
    sign(msg, sk, rng = randomBytes2) {
      const { point: R, scalar: r } = genPointScalarPair(rng);
      const PK = Point.BASE.multiply(sk);
      const c = this.challenge(R, PK, msg);
      const z = Fn2.add(r, Fn2.mul(c, sk));
      return [R, z];
    },
    verify(msg, R, z, PK) {
      if (adjustPointHook)
        PK = adjustPointHook(PK);
      if (adjustPointHook)
        R = adjustPointHook(R);
      const c = this.challenge(R, PK, msg);
      const zB = Point.BASE.multiplyUnsafe(z);
      const cA = PK.multiplyUnsafe(c);
      let check = zB.subtract(cA).subtract(R);
      if (check.clearCofactor)
        check = check.clearCofactor();
      return Point.ZERO.equals(check);
    }
  };
  const validateSecretShare = (identifier, commitment, signingShare) => {
    if (!Point.BASE.multiply(signingShare).equals(evalutateVSS(identifier, commitment)))
      throw new Error("invalid secret share");
  };
  const Identifier = {
    fromNumber(n) {
      if (!Number.isSafeInteger(n))
        throw new Error("expected safe interger");
      return serializeIdentifier(BigInt(n));
    },
    // Not in spec, but in FROST implementation,
    // seems useful and nice, no need to sync identifiers (would require more interactions)
    derive(s) {
      astring(s, "s");
      return serializeIdentifier(HID(utf8ToBytes(s)));
    }
  };
  const generateNonce = (secret, rng = randomBytes2) => H3(concatBytes2(rng(32), Fn2.toBytes(secret)));
  const getGroupCommitment = (GPK, commitmentList, msg) => {
    const CL = commitmentList.map((i) => [
      i.identifier,
      parseIdentifier(i.identifier),
      parsePoint(i.hiding),
      parsePoint(i.binding)
    ]);
    CL.sort((a, b) => a[1] < b[1] ? -1 : a[1] > b[1] ? 1 : 0);
    const Cbytes = [];
    for (const [_, id, hC, bC] of CL)
      Cbytes.push(Fn2.toBytes(id), serializePoint(hC), serializePoint(bC));
    const encodedCommitmentHash = H5(concatBytes2(...Cbytes));
    const rhoPrefix = concatBytes2(serializePoint(GPK), H4(msg), encodedCommitmentHash);
    const bindingFactors = /* @__PURE__ */ new Map();
    for (const [i, id] of CL) {
      bindingFactors.set(i, H1(concatBytes2(rhoPrefix, Fn2.toBytes(id))));
    }
    let hidingSum = Point.ZERO;
    const points = [];
    const scalars = [];
    for (const [i, _, hC, bC] of CL) {
      if (Point.ZERO.equals(hC) || Point.ZERO.equals(bC))
        throw new Error("infinity commitment");
      hidingSum = hidingSum.add(hC);
      points.push(bC);
      scalars.push(bindingFactors.get(i));
    }
    const groupCommitment = hidingSum.add(msm(points, scalars));
    const identifiers = CL.map((i) => i[1]);
    return { identifiers, groupCommitment, bindingFactors };
  };
  const prepareShare = (PK, commitmentList, msg, identifier) => {
    const GPK = adjustPoint(parsePoint(PK));
    const id = parseIdentifier(identifier);
    const { identifiers, groupCommitment, bindingFactors } = getGroupCommitment(GPK, commitmentList, msg);
    const bindingFactor = bindingFactors.get(identifier);
    const lambda = deriveInterpolatingValue(identifiers, id);
    const challenge2 = Basic.challenge(groupCommitment, GPK, msg);
    return { lambda, challenge: challenge2, bindingFactor, groupCommitment };
  };
  Object.freeze(Identifier);
  const frost = {
    Identifier,
    // DKG is Distributed Key Generation, not Trusted Dealer Key Generation.
    DKG: Object.freeze({
      // NOTE: we allow to pass secret scalar from user side,
      // this way it can be derived, instead of random generation
      round1: (id, signers, secret, rng = randomBytes2) => {
        const idNum = parseIdentifier(id, "id");
        validateSigners(signers);
        const { coefficients, commitment } = generateSecretPolynomial(signers, secret, void 0, rng);
        const proofOfKnowledge = ProofOfKnowledge.compute(idNum, coefficients, commitment, rng);
        const commitmentBytes = commitment.map(serializePoint);
        const round1Public = {
          identifier: serializeIdentifier(idNum),
          commitment: commitmentBytes,
          proofOfKnowledge
        };
        const round1Secret = {
          identifier: idNum,
          coefficients,
          commitment: commitment.map(serializePoint),
          // Copy threshold metadata instead of retaining the caller-owned object by reference.
          signers: { min: signers.min, max: signers.max },
          step: 1
        };
        return { public: round1Public, secret: round1Secret };
      },
      round2: (secret, others, identifiers = void 0) => {
        validateObject(secret, { identifier: "bigint", commitment: "object", signers: "object" }, { coefficients: "object", round1Cache: "object", round2Cache: "object", step: "number" }, "secret");
        validateSigners(secret.signers, "secret.signers");
        aarray(others, "others");
        if (others.length !== secret.signers.max - 1)
          throw new Error("wrong number of round1 packages");
        const round1Cache = _getOwnOption(secret, "round1Cache");
        const round2Cache = _getOwnOption(secret, "round2Cache");
        const coefficients = _getOwnOption(secret, "coefficients");
        if (!coefficients || _getOwnOption(secret, "step") === 3)
          throw new Error("round3 package used in round2");
        const round1Transcript = canonicalRound1Packages(others);
        if (identifiers !== void 0) {
          if (!Array.isArray(identifiers))
            throw new TypeError("identifiers must be an array");
          const rosterSize = secret.signers.max;
          if (identifiers.length !== rosterSize)
            throw new RangeError("identifiers should be array of " + rosterSize);
          const roster = /* @__PURE__ */ new Set();
          for (let i = 0; i < rosterSize; i++) {
            const id = identifiers[i];
            parseIdentifier(id, `identifiers[${i}]`);
            if (roster.has(id))
              throw new RangeError("duplicated id in identifiers");
            roster.add(id);
          }
          if (!roster.has(serializeIdentifier(secret.identifier)))
            throw new RangeError("identifiers must include the local participant");
          for (const p of round1Transcript)
            if (!roster.has(p.identifier))
              throw new RangeError("round1 package identifier is outside roster");
        }
        if (round2Cache !== void 0) {
          if (round1Cache === void 0 || !equalRound1Transcripts(round1Cache, round1Transcript))
            throw new Error("round1 packages do not match authenticated transcript");
          return round2Cache;
        }
        const res = {};
        for (const p of round1Transcript) {
          if (p.commitment.length !== secret.signers.min)
            throw new Error("wrong number of commitments");
          const id = parseIdentifier(p.identifier);
          if (id === secret.identifier)
            throw new Error("duplicate id=" + serializeIdentifier(id));
          ProofOfKnowledge.validate(id, p.commitment, p.proofOfKnowledge);
          for (const c of p.commitment)
            parsePoint(c);
          if (Object.prototype.hasOwnProperty.call(res, p.identifier))
            throw new Error("Duplicate id=" + id);
          const signingShare = Fn2.toBytes(polynomialEvaluate(id, coefficients));
          res[p.identifier] = {
            identifier: serializeIdentifier(secret.identifier),
            signingShare
          };
        }
        secret.round1Cache = round1Transcript;
        secret.round2Cache = res;
        secret.step = 2;
        return res;
      },
      round3: (secret, round1, round2) => {
        validateObject(secret, { identifier: "bigint", commitment: "object", signers: "object" }, { coefficients: "object", round1Cache: "object", round2Cache: "object", step: "number" }, "secret");
        validateSigners(secret.signers, "secret.signers");
        aarray(round1, "round1");
        aarray(round2, "round2");
        if (round1.length !== secret.signers.max - 1)
          throw new Error("wrong length of round1 packages");
        const round1Transcript = _getOwnOption(secret, "round1Cache");
        const coefficients = _getOwnOption(secret, "coefficients");
        if (!coefficients || _getOwnOption(secret, "step") !== 2)
          throw new Error("round2 package used in round3");
        if (!round1Transcript)
          throw new Error("round2 package used in round3");
        const suppliedRound1 = canonicalRound1Packages(round1);
        if (!equalRound1Transcripts(round1Transcript, suppliedRound1))
          throw new Error("round1 packages do not match authenticated transcript");
        if (round2.length !== round1Transcript.length)
          throw new Error("wrong length of round2 packages");
        const merged = /* @__PURE__ */ new Map();
        for (const r1 of round1Transcript) {
          if (!r1.identifier || !r1.commitment)
            throw new Error("wrong round1 share");
          merged.set(r1.identifier, { ...r1 });
        }
        for (const r2 of round2) {
          if (!r2.identifier || !r2.signingShare)
            throw new Error("wrong round2 share");
          const id = serializeIdentifier(parseIdentifier(r2.identifier));
          const r1 = merged.get(id);
          if (!r1)
            throw new Error("round1 share for " + id + " is missing");
          r1.signingShare = r2.signingShare;
        }
        if (merged.size !== round1Transcript.length)
          throw new Error("mismatch identifiers between rounds");
        let signingShare = Fn2.ZERO;
        if (secret.commitment.length !== secret.signers.min)
          throw new Error("wrong commitments length");
        const localCommitment = secret.commitment.map(parsePoint);
        const localShare = polynomialEvaluate(secret.identifier, coefficients);
        validateSecretShare(secret.identifier, localCommitment, localShare);
        const localCommitmentBytes = localCommitment.map(serializePoint);
        const commitments = /* @__PURE__ */ new Map([
          [serializeIdentifier(secret.identifier), localCommitmentBytes]
        ]);
        for (const [k, v] of merged) {
          if (!v.signingShare || !v.commitment)
            throw new Error("mismatch identifiers");
          const id = parseIdentifier(k);
          const signingSharePart = parseScalar(v.signingShare);
          const commitment = v.commitment.map(parsePoint);
          validateSecretShare(secret.identifier, commitment, signingSharePart);
          signingShare = Fn2.add(signingShare, signingSharePart);
          const idSer = serializeIdentifier(id);
          if (commitments.has(idSer))
            throw new Error("duplicated id=" + idSer);
          commitments.set(idSer, v.commitment);
        }
        signingShare = Fn2.add(signingShare, localShare);
        const mergedCommitment = new Array(secret.signers.min).fill(Point.ZERO);
        for (const v of commitments.values()) {
          if (v.length !== secret.signers.min)
            throw new Error("wrong commitments length");
          for (let i = 0; i < v.length; i++)
            mergedCommitment[i] = mergedCommitment[i].add(parsePoint(v[i]));
        }
        const mergedCommitmentBytes = mergedCommitment.map(serializePoint);
        const verifyingShares = Object.fromEntries(Array.from(commitments.keys(), (k) => [
          k,
          serializePoint(evalutateVSS(parseIdentifier(k), mergedCommitment))
        ]));
        let res = {
          public: {
            signers: { min: secret.signers.min, max: secret.signers.max },
            commitments: mergedCommitmentBytes,
            verifyingShares: Object.fromEntries(Object.entries(verifyingShares).map(([k, v]) => [k, v.slice()]))
          },
          secret: {
            identifier: serializeIdentifier(secret.identifier),
            signingShare: Fn2.toBytes(signingShare)
          }
        };
        if (adjustDKG)
          res = adjustDKG(res);
        for (let i = 0; i < coefficients.length; i++)
          coefficients[i] -= coefficients[i];
        delete secret.coefficients;
        delete secret.round1Cache;
        delete secret.round2Cache;
        secret.step = 3;
        return res;
      },
      clean(secret) {
        validateObject(secret, { identifier: "bigint", commitment: "object", signers: "object" }, { coefficients: "object", round1Cache: "object", round2Cache: "object", step: "number" }, "secret");
        secret.identifier -= secret.identifier;
        const coefficients = _getOwnOption(secret, "coefficients");
        if (coefficients) {
          for (let i = 0; i < coefficients.length; i++)
            coefficients[i] -= coefficients[i];
        }
        delete secret.round1Cache;
        delete secret.round2Cache;
        secret.step = 3;
      }
    }),
    // Trusted dealer setup
    // Generates keys for all participants
    trustedDealer(signers, identifiers, secret, rng = randomBytes2) {
      validateSigners(signers);
      if (identifiers === void 0) {
        identifiers = [];
        for (let i = 1; i <= signers.max; i++)
          identifiers.push(Identifier.fromNumber(i));
      } else {
        aarray(identifiers, "identifiers");
        if (identifiers.length !== signers.max)
          throw new Error("identifiers should be array of " + signers.max);
      }
      const identifierNums = /* @__PURE__ */ new Map();
      for (const id of identifiers) {
        const idNum = parseIdentifier(id);
        if (identifierNums.has(id))
          throw new Error("duplicated id=" + id);
        identifierNums.set(id, idNum);
      }
      const sp = generateSecretPolynomial(signers, secret, void 0, rng);
      const commitmentBytes = sp.commitment.map(serializePoint);
      const secretShares = {};
      const verifyingShares = {};
      for (const id of identifiers) {
        const signingShare = polynomialEvaluate(identifierNums.get(id), sp.coefficients);
        verifyingShares[id] = serializePoint(Point.BASE.multiply(signingShare));
        secretShares[id] = {
          identifier: id,
          signingShare: Fn2.toBytes(signingShare)
        };
      }
      return {
        public: {
          signers: { min: signers.min, max: signers.max },
          commitments: commitmentBytes,
          verifyingShares
        },
        secretShares
      };
    },
    // Validate secret (from trusted dealer or DKG)
    validateSecret(secret, pub) {
      validateObject(secret, { identifier: "string", signingShare: "object" }, {}, "secret");
      abytes2(secret.signingShare, Fn2.BYTES, "secret.signingShare");
      validateObject(pub, {
        signers: "object",
        commitments: "object",
        verifyingShares: "object"
      }, {}, "pub");
      validateSigners(pub.signers, "pub.signers");
      aarray(pub.commitments, "pub.commitments");
      const id = parseIdentifier(secret.identifier);
      const commitment = pub.commitments.map(parsePoint);
      const signingShare = Fn2.fromBytes(secret.signingShare);
      validateSecretShare(id, commitment, signingShare);
    },
    // Actual signing
    // Round 1: each participant commit to nonces
    // Nonces kept private, commitments sent to coordinator (or every other participant)
    // NOTE: we don't need the message at this point, which lets a coordinator
    // keep multiple nonce commitments per participant in advance and skip
    // round1 for signing.
    // But then each participant needs to remember generated shares
    commit(secret, rng = randomBytes2) {
      validateObject(secret, { identifier: "string", signingShare: "object" }, {}, "secret");
      abytes2(secret.signingShare, Fn2.BYTES, "secret.signingShare");
      if (typeof rng !== "function")
        throw new TypeError('"rng" expected function, got type=' + typeof rng);
      const secretScalar = Fn2.fromBytes(secret.signingShare);
      const hiding = generateNonce(secretScalar, rng);
      const binding = generateNonce(secretScalar, rng);
      const nonces = {
        hiding: Fn2.toBytes(hiding),
        binding: Fn2.toBytes(binding)
      };
      return { nonces, commitments: nonceCommitments(secret.identifier, nonces) };
    },
    // Round2: sign. Each participant creates a signature share from the secret
    // and the selected nonce commitments.
    signShare(secret, pub, nonces, commitmentList, msg) {
      validateObject(secret, { identifier: "string", signingShare: "object" }, {}, "secret");
      abytes2(secret.signingShare, Fn2.BYTES, "secret.signingShare");
      validateObject(pub, {
        signers: "object",
        commitments: "object",
        verifyingShares: "object"
      }, {}, "pub");
      validateSigners(pub.signers, "pub.signers");
      aarray(pub.commitments, "pub.commitments");
      validateObject(nonces, { hiding: "object", binding: "object" }, {}, "nonces");
      abytes2(nonces.hiding, Fn2.BYTES, "nonces.hiding");
      abytes2(nonces.binding, Fn2.BYTES, "nonces.binding");
      aarray(commitmentList, "commitmentList");
      msg = copyBytes2(abytes2(msg, void 0, "msg"));
      validateCommitmentsNum(pub.signers, commitmentList.length);
      commitmentList = copyCommitmentList(commitmentList);
      const hidingNonce0 = Fn2.fromBytes(nonces.hiding);
      const bindingNonce0 = Fn2.fromBytes(nonces.binding);
      if (Fn2.is0(hidingNonce0) || Fn2.is0(bindingNonce0))
        throw new Error("signing nonces already used");
      const expectedCommitment = {
        identifier: secret.identifier,
        hiding: serializePoint(Point.BASE.multiply(hidingNonce0)),
        binding: serializePoint(Point.BASE.multiply(bindingNonce0))
      };
      const commitment = commitmentList.find((i) => i.identifier === secret.identifier);
      if (!commitment)
        throw new Error("missing signer commitment");
      if (bytesToHex2(commitment.hiding) !== bytesToHex2(expectedCommitment.hiding) || bytesToHex2(commitment.binding) !== bytesToHex2(expectedCommitment.binding))
        throw new Error("incorrect signer commitment");
      if (adjustSecret)
        secret = adjustSecret(secret, pub);
      if (adjustPublic)
        pub = adjustPublic(pub);
      const SK = Fn2.fromBytes(secret.signingShare);
      const { lambda, challenge: challenge2, bindingFactor, groupCommitment } = prepareShare(pub.commitments[0], commitmentList, msg, secret.identifier);
      const N = adjustNonces ? adjustNonces(groupCommitment, nonces) : nonces;
      const hidingNonce = adjustNonces ? Fn2.fromBytes(N.hiding) : hidingNonce0;
      const bindingNonce = adjustNonces ? Fn2.fromBytes(N.binding) : bindingNonce0;
      const t = Fn2.mul(Fn2.mul(lambda, SK), challenge2);
      const t2 = Fn2.mul(bindingNonce, bindingFactor);
      const r = Fn2.toBytes(Fn2.add(Fn2.add(hidingNonce, t2), t));
      nonces.hiding.fill(0);
      nonces.binding.fill(0);
      return r;
    },
    // Each participant (or coordinator) can verify signatures from other participants
    verifyShare(pub, commitmentList, msg, identifier, sigShare) {
      validateObject(pub, {
        signers: "object",
        commitments: "object",
        verifyingShares: "object"
      }, {}, "pub");
      validateSigners(pub.signers, "pub.signers");
      aarray(pub.commitments, "pub.commitments");
      aarray(commitmentList, "commitmentList");
      msg = copyBytes2(abytes2(msg, void 0, "msg"));
      parseIdentifier(identifier);
      sigShare = copyBytes2(abytes2(sigShare, Fn2.BYTES, "sigShare"));
      commitmentList = copyCommitmentList(commitmentList);
      const comm = commitmentList.find((i) => i.identifier === identifier);
      if (!comm)
        throw new Error("cannot find identifier commitment");
      if (!Object.prototype.hasOwnProperty.call(pub.verifyingShares, identifier))
        throw new Error("cannot find identifier verifying share");
      abytes2(pub.verifyingShares[identifier], pointLength, "verifyingShare");
      abytes2(comm.hiding, pointLength, "hiding");
      abytes2(comm.binding, pointLength, "binding");
      try {
        for (const p of [pub.verifyingShares[identifier], comm.hiding, comm.binding])
          parsePoint(p);
      } catch {
        return false;
      }
      if (adjustPublic)
        pub = adjustPublic(pub);
      const PK = parsePoint(pub.verifyingShares[identifier]);
      const hidingNonceCommitment = parsePoint(comm.hiding);
      const bindingNonceCommitment = parsePoint(comm.binding);
      const z = parseShare(sigShare);
      if (z === void 0)
        return false;
      const { lambda, challenge: challenge2, bindingFactor, groupCommitment } = prepareShare(pub.commitments[0], commitmentList, msg, identifier);
      let commShare = hidingNonceCommitment.add(bindingNonceCommitment.multiplyUnsafe(bindingFactor));
      if (adjustGroupCommitmentShare)
        commShare = adjustGroupCommitmentShare(groupCommitment, commShare);
      const l = Point.BASE.multiplyUnsafe(z);
      const r = commShare.add(PK.multiplyUnsafe(Fn2.mul(challenge2, lambda)));
      return l.equals(r);
    },
    // Aggregate multiple signature shares into groupSignature
    aggregate(pub, commitmentList, msg, sigShares) {
      validateObject(pub, {
        signers: "object",
        commitments: "object",
        verifyingShares: "object"
      }, {}, "pub");
      validateSigners(pub.signers, "pub.signers");
      aarray(pub.commitments, "pub.commitments");
      aarray(commitmentList, "commitmentList");
      msg = copyBytes2(abytes2(msg, void 0, "msg"));
      validateObject(sigShares, {}, {}, "sigShares");
      const rawPub = pub;
      if (adjustPublic)
        pub = adjustPublic(pub);
      try {
        validateCommitmentsNum(pub.signers, commitmentList.length);
      } catch {
        throw new AggErr("aggregation failed", []);
      }
      commitmentList = copyCommitmentList(commitmentList);
      const ids = commitmentList.map((i) => i.identifier);
      const seen = /* @__PURE__ */ new Set();
      for (const id of ids) {
        if (seen.has(id))
          throw new AggErr("aggregation failed", []);
        seen.add(id);
      }
      if (ids.length !== Object.keys(sigShares).length)
        throw new AggErr("aggregation failed", []);
      for (const id of ids) {
        if (!Object.prototype.hasOwnProperty.call(sigShares, id) || !Object.prototype.hasOwnProperty.call(pub.verifyingShares, id))
          throw new AggErr("aggregation failed", []);
      }
      const shares = ids.map((id) => {
        const bytes = sigShares[id];
        return isBytes2(bytes) ? copyBytes2(bytes) : bytes;
      });
      const scalars = shares.map(parseShare);
      const GPK = parsePoint(pub.commitments[0]);
      const { groupCommitment } = getGroupCommitment(GPK, commitmentList, msg);
      let z = Fn2.ZERO;
      for (const zi of scalars)
        if (zi !== void 0)
          z = Fn2.add(z, zi);
      if (scalars.includes(void 0) || !Basic.verify(msg, groupCommitment, z, GPK)) {
        const cheaters = ids.filter((id, i) => scalars[i] === void 0 || !this.verifyShare(rawPub, commitmentList, msg, id, shares[i]));
        throw new AggErr("aggregation failed", cheaters);
      }
      return Signature.encode(groupCommitment, z);
    },
    // Basic sign/verify using single key
    sign(msg, secretKey) {
      let sk = Fn2.fromBytes(secretKey);
      if (adjustScalar)
        sk = adjustScalar(sk);
      const [R, z] = Basic.sign(msg, sk);
      return Signature.encode(R, z);
    },
    verify(sig, msg, publicKey) {
      abytes2(publicKey, parsePublicKey ? void 0 : pointLength, "publicKey");
      const customPK = parsePublicKey ? parsePublicKey(publicKey) : void 0;
      abytes2(sig, void 0, "sig");
      const fullSig = adjustTx ? adjustTx.decode(sig) : sig;
      abytes2(fullSig, pointLength + Fn2.BYTES, "sig");
      abytes2(msg, void 0, "msg");
      let PK, R, z;
      try {
        PK = customPK ? validatePublicPoint(customPK) : parsePoint(publicKey);
        R = parsePoint(fullSig.subarray(0, -Fn2.BYTES));
        z = parseScalar(fullSig.subarray(-Fn2.BYTES));
      } catch {
        return false;
      }
      return Basic.verify(msg, R, z, PK);
    },
    // Combine multiple secret shares to restore secret
    combineSecret(shares, signers) {
      aarray(shares, "shares");
      validateSigners(signers);
      if (shares.length < signers.min || shares.length > signers.max)
        throw new Error("wrong secret shares array");
      const points = [];
      const seen = /* @__PURE__ */ new Set();
      for (const s of shares) {
        const idNum = parseIdentifier(s.identifier);
        const id = serializeIdentifier(idNum);
        if (seen.has(id))
          throw new Error("duplicated id=" + id);
        seen.add(id);
        points.push([idNum, Fn2.fromBytes(s.signingShare)]);
      }
      const xCoords = points.map(([x]) => x);
      let res = Fn2.ZERO;
      for (const [x, y] of points)
        res = Fn2.add(res, Fn2.mul(y, deriveInterpolatingValue(xCoords, x)));
      return Fn2.toBytes(res);
    },
    // Utils
    utils: Object.freeze({
      Fn: Fn2,
      // NOTE: we re-export it here because it may be different from Point.Fn (ed448 is fun!)
      // Test RNG overrides still go through noble's non-zero scalar derivation; this is not a raw
      // "bytes become scalar" escape hatch.
      randomScalar: (rng = randomBytes2) => Fn2.toBytes(genPointScalarPair(rng).scalar),
      generateSecretPolynomial: (signers, secret, coeffs, rng) => {
        const res = generateSecretPolynomial(signers, secret, coeffs, rng);
        return {
          ...res,
          commitment: res.commitment.map(serializePoint)
        };
      }
    })
  };
  return Object.freeze(frost);
}
var validateSigners, validateCommitmentsNum, AggErr;
var init_frost = __esm({
  "../dl/node_modules/@noble/curves/abstract/frost.js"() {
    init_utils();
    init_utils2();
    init_curve();
    init_fft();
    init_modular();
    validateSigners = (signers, title = "signers") => {
      validateObject(signers, { min: "number", max: "number" }, {}, title);
      anumber2(signers.min, title + ".min");
      anumber2(signers.max, title + ".max");
      if (signers.min < 2 || signers.max < 2 || signers.min > signers.max)
        throw new RangeError("Wrong signers info: min=" + signers.min + " max=" + signers.max);
    };
    validateCommitmentsNum = (signers, len) => {
      if (len < signers.min || len > signers.max)
        throw new Error("Wrong number of commitments=" + len);
    };
    AggErr = class extends Error {
      constructor(msg, cheaters) {
        super(msg);
        // Empty means aggregation failed before per-share verification could attribute a signer.
        __publicField(this, "cheaters");
        this.cheaters = cheaters;
      }
    };
  }
});

// ../dl/node_modules/@noble/curves/abstract/montgomery.js
function cmask(P, swap) {
  return P + swap - (swap >> _1n5 << _1n5);
}
function cswap(P) {
  const offset = BigInt(6) * P;
  return (mask, x_2, x_3) => {
    const sum = x_2 + x_3;
    const d = offset + x_3 - x_2;
    const a = (d * mask + x_2) % P;
    return { x_2: a, x_3: sum - a };
  };
}
function validateOpts(curve) {
  validateObject(curve, {
    P: "bigint",
    type: "string",
    adjustScalarBytes: "function",
    powPminus2: "function"
  }, {
    randomBytes: "function",
    scalarMultBase: "function"
  });
  const c = curve;
  return Object.freeze({
    ...c,
    P: c.P,
    type: c.type,
    adjustScalarBytes: c.adjustScalarBytes,
    powPminus2: c.powPminus2,
    randomBytes: _getOwnOption(c, "randomBytes"),
    scalarMultBase: _getOwnOption(c, "scalarMultBase")
  });
}
function montgomery(curveDef) {
  const CURVE = validateOpts(curveDef);
  const { P, type, adjustScalarBytes: adjustScalarBytes2, powPminus2, randomBytes: rand } = CURVE;
  const mulBaseHook = CURVE.scalarMultBase;
  const is25519 = type === "x25519";
  if (!is25519 && type !== "x448")
    throw new Error("invalid type");
  const randomBytes_ = rand === void 0 ? randomBytes2 : rand;
  const montgomeryBits = is25519 ? 255 : 448;
  const swap = cswap(P);
  const fieldLen = is25519 ? 32 : 56;
  const Gu = is25519 ? BigInt(9) : BigInt(5);
  const a24 = is25519 ? BigInt(121665) : BigInt(39081);
  const minScalar = is25519 ? _2n3 ** BigInt(254) : _2n3 ** BigInt(447);
  const maxAdded = is25519 ? BigInt(8) * (_2n3 ** BigInt(251) - _1n5) : BigInt(4) * (_2n3 ** BigInt(445) - _1n5);
  const maxScalar = minScalar + maxAdded + _1n5;
  const modP = (n) => mod(n, P);
  const GuBytes = encodeU(Gu);
  function encodeU(u) {
    return numberToBytesLE(modP(u), fieldLen);
  }
  function decodeU(u) {
    const _u = copyBytes2(abytes2(u, fieldLen, "uCoordinate"));
    if (is25519)
      _u[31] &= 127;
    return modP(bytesToNumberLE(_u));
  }
  function decodeScalar(scalar) {
    return bytesToNumberLE(adjustScalarBytes2(copyBytes2(abytes2(scalar, fieldLen, "scalar"))));
  }
  const lowOrderU = new Set(is25519 ? [
    _0n5,
    _1n5,
    P - _1n5,
    BigInt("325606250916557431795983626356110631294008115727848805560023387167927233504"),
    BigInt("39382357235489614581723060781553021112529911719440698176882885853963445705823")
  ] : [_0n5, _1n5, P - _1n5]);
  function scalarMult(scalar, u) {
    const pointU = decodeU(u);
    if (lowOrderU.has(pointU))
      throw new Error("invalid private or public key received");
    const pu = montgomeryLadder(pointU, decodeScalar(scalar));
    if (pu === _0n5)
      throw new Error("invalid private or public key received");
    return encodeU(pu);
  }
  function scalarMultBase(scalar) {
    if (mulBaseHook === void 0)
      return scalarMult(scalar, GuBytes);
    const k = decodeScalar(scalar);
    aInRange("scalar", k, minScalar, maxScalar);
    const pu = modP(mulBaseHook(k));
    if (pu === _0n5)
      throw new Error("invalid private or public key received");
    return encodeU(pu);
  }
  const getPublicKey = scalarMultBase;
  const getSharedSecret = scalarMult;
  function montgomeryLadder(u, scalar) {
    aInRange("u", u, _0n5, P);
    aInRange("scalar", scalar, minScalar, maxScalar);
    const k = scalar;
    const x_1 = P + u;
    let x_2 = _1n5;
    let z_2 = _0n5;
    let x_3 = u;
    let z_3 = _1n5;
    const kx = k ^ k >> _1n5;
    for (let t = BigInt(montgomeryBits - 1); t >= _0n5; t--) {
      const mask2 = cmask(P, kx >> t);
      ({ x_2, x_3 } = swap(mask2, x_2, x_3));
      ({ x_2: z_2, x_3: z_3 } = swap(mask2, z_2, z_3));
      const A = x_2 + z_2;
      const AA = modP(A * A);
      const B = x_2 - z_2;
      const BB = modP(B * B);
      const E = AA - BB;
      const C = x_3 + z_3;
      const D = x_3 - z_3;
      const DA = modP(D * A);
      const CB = modP(C * B);
      const dacb = DA + CB;
      const da_cb = DA - CB;
      x_3 = modP(dacb * dacb);
      z_3 = modP(x_1 * modP(da_cb * da_cb));
      x_2 = modP(AA * BB);
      z_2 = modP(E * (AA + modP(a24 * E)));
    }
    const mask = cmask(P, k);
    ({ x_2, x_3 } = swap(mask, x_2, x_3));
    ({ x_2: z_2, x_3: z_3 } = swap(mask, z_2, z_3));
    const z2 = powPminus2(z_2);
    return modP(x_2 * z2);
  }
  const lengths = {
    secretKey: fieldLen,
    publicKey: fieldLen,
    seed: fieldLen
  };
  const randomSecretKey = (seed) => {
    seed = seed === void 0 ? randomBytes_(fieldLen) : seed;
    abytes2(seed, lengths.seed, "seed");
    return seed;
  };
  const utils = { randomSecretKey };
  Object.freeze(lengths);
  Object.freeze(utils);
  return Object.freeze({
    keygen: createKeygen(randomSecretKey, getPublicKey),
    getSharedSecret,
    getPublicKey,
    scalarMult,
    scalarMultBase,
    utils,
    GuBytes: GuBytes.slice(),
    lengths
  });
}
var _0n5, _1n5, _2n3;
var init_montgomery = __esm({
  "../dl/node_modules/@noble/curves/abstract/montgomery.js"() {
    init_utils2();
    init_curve();
    init_modular();
    /*! noble-curves - MIT License (c) 2022 Paul Miller (paulmillr.com) */
    _0n5 = /* @__PURE__ */ BigInt(0);
    _1n5 = /* @__PURE__ */ BigInt(1);
    _2n3 = /* @__PURE__ */ BigInt(2);
  }
});

// ../dl/node_modules/@noble/curves/abstract/oprf.js
function createOPRF(opts) {
  validateObject(opts, {
    name: "string",
    hash: "function",
    hashToScalar: "function",
    hashToGroup: "function"
  });
  const Point = _getOwnOption(opts, "Point");
  validatePointCons(Point);
  const { name, hash, hashToGroup: hashToGroupHook, hashToScalar } = opts;
  const { Fn: Fn2 } = Point;
  const invertSecret = (value) => invertCt(value, Fn2.ORDER);
  const hashToGroup = (msg, ctx) => hashToGroupHook(msg, {
    DST: concatBytes2(asciiToBytes("HashToGroup-"), ctx)
  });
  const hashToScalarPrefixed = (msg, ctx) => hashToScalar(msg, { DST: concatBytes2(_DST_scalarBytes, ctx) });
  const randomScalar = (rng = randomBytes2) => {
    if (typeof rng !== "function")
      throw new TypeError('"rng" expected function, got type=' + typeof rng);
    const t = mapHashToField(rng(getMinHashLength(Fn2.ORDER)), Fn2.ORDER, Fn2.isLE);
    return Fn2.isLE ? bytesToNumberLE(t) : bytesToNumberBE(t);
  };
  const msm = (points, scalars) => mulAddUnsafe(Point, points, scalars);
  const getCtx = (mode) => concatBytes2(asciiToBytes("OPRFV1-"), new Uint8Array([mode]), asciiToBytes("-" + name));
  const ctxOPRF = getCtx(0);
  const ctxVOPRF = getCtx(1);
  const ctxPOPRF = getCtx(2);
  function encode(...args) {
    const res2 = [];
    for (const a of args) {
      if (typeof a === "number")
        res2.push(numberToBytesBE(a, 2));
      else if (typeof a === "string")
        res2.push(asciiToBytes(a));
      else {
        abytes2(a);
        res2.push(numberToBytesBE(a.length, 2), a);
      }
    }
    return concatBytes2(...res2);
  }
  const inputBytes = (title, bytes) => {
    abytes2(bytes, void 0, title);
    if (bytes.length > 65535)
      throw new Error(`"${title}" expected Uint8Array of length <= 65535, got length=${bytes.length}`);
    return bytes;
  };
  const hashInput = (...bytes) => hash(encode(...bytes, "Finalize"));
  function getTranscripts(B, C, D, ctx) {
    const Bm = B.toBytes();
    const seed = hash(encode(Bm, concatBytes2(asciiToBytes("Seed-"), ctx)));
    const res2 = [];
    for (let i = 0; i < C.length; i++) {
      const Ci = C[i].toBytes();
      const Di = D[i].toBytes();
      const di = hashToScalarPrefixed(encode(seed, i, Ci, Di, "Composite"), ctx);
      res2.push(di);
    }
    return res2;
  }
  function computeComposites(B, C, D, ctx) {
    const T = getTranscripts(B, C, D, ctx);
    const M = msm(C, T);
    const Z = msm(D, T);
    return { M, Z };
  }
  function computeCompositesFast(k, B, C, D, ctx) {
    const T = getTranscripts(B, C, D, ctx);
    const M = msm(C, T);
    const Z = M.multiply(k);
    return { M, Z };
  }
  function challengeTranscript(B, M, Z, t2, t3, ctx) {
    const [Bm, a0, a1, a2, a3] = [B, M, Z, t2, t3].map((i) => i.toBytes());
    return hashToScalarPrefixed(encode(Bm, a0, a1, a2, a3, "Challenge"), ctx);
  }
  function generateProof(ctx, k, B, C, D, rng) {
    const { M, Z } = computeCompositesFast(k, B, C, D, ctx);
    const r = randomScalar(rng);
    const t2 = Point.BASE.multiply(r);
    const t3 = M.multiply(r);
    const c = challengeTranscript(B, M, Z, t2, t3, ctx);
    const s = Fn2.sub(r, Fn2.mul(c, k));
    return concatBytes2(...[c, s].map((i) => Fn2.toBytes(i)));
  }
  function verifyProof(ctx, B, C, D, proof) {
    abytes2(proof, 2 * Fn2.BYTES);
    const { M, Z } = computeComposites(B, C, D, ctx);
    const [c, s] = [proof.subarray(0, Fn2.BYTES), proof.subarray(Fn2.BYTES)].map((f) => Fn2.fromBytes(f));
    const t2 = msm([Point.BASE, B], [s, c]);
    const t3 = msm([M, Z], [s, c]);
    const expectedC = challengeTranscript(B, M, Z, t2, t3, ctx);
    if (!Fn2.eql(c, expectedC))
      throw new Error("proof verification failed");
  }
  function generateKeyPair() {
    const skS = randomScalar();
    const pkS = Point.BASE.multiply(skS);
    return { secretKey: Fn2.toBytes(skS), publicKey: pkS.toBytes() };
  }
  function deriveKeyPair(ctx, seed, info) {
    abytes2(seed, 32, "seed");
    info = inputBytes("keyInfo", info);
    const dst = concatBytes2(asciiToBytes("DeriveKeyPair"), ctx);
    const msg = concatBytes2(seed, encode(info), Uint8Array.of(0));
    for (let counter = 0; counter <= 255; counter++) {
      msg[msg.length - 1] = counter;
      const skS = hashToScalar(msg, { DST: dst });
      if (Fn2.is0(skS))
        continue;
      return {
        secretKey: Fn2.toBytes(skS),
        publicKey: Point.BASE.multiply(skS).toBytes()
      };
    }
    throw new Error("Cannot derive key");
  }
  const pointLength = Point.BASE.toBytes().length;
  const wirePoint = (label, bytes) => {
    const point = Point.fromBytes(bytes);
    if (point.equals(Point.ZERO))
      throw new Error(label + " point at infinity");
    if (bytes.length !== pointLength)
      throw new RangeError(label + " point encoding");
    return point;
  };
  function blind(ctx, input, rng = randomBytes2) {
    input = inputBytes("input", input);
    const blind2 = randomScalar(rng);
    const inputPoint = hashToGroup(input, ctx);
    if (inputPoint.equals(Point.ZERO))
      throw new Error("Input point at infinity");
    const blinded = inputPoint.multiply(blind2);
    return { blind: Fn2.toBytes(blind2), blinded: blinded.toBytes() };
  }
  const secretScalar = (bytes) => {
    const scalar = Fn2.fromBytes(bytes);
    if (!Fn2.isValidNot0(scalar))
      throw new RangeError("secretKey must be non-zero");
    return scalar;
  };
  function evaluate(ctx, secretKey, input) {
    input = inputBytes("input", input);
    const skS = secretScalar(secretKey);
    const inputPoint = hashToGroup(input, ctx);
    if (inputPoint.equals(Point.ZERO))
      throw new Error("Input point at infinity");
    const unblinded = inputPoint.multiply(skS).toBytes();
    return hashInput(input, unblinded);
  }
  const oprf = Object.freeze({
    generateKeyPair,
    deriveKeyPair: (seed, keyInfo) => deriveKeyPair(ctxOPRF, seed, keyInfo),
    blind: (input, rng = randomBytes2) => blind(ctxOPRF, input, rng),
    blindEvaluate(secretKey, blindedPoint) {
      const skS = secretScalar(secretKey);
      const elm = wirePoint("blinded", blindedPoint);
      return elm.multiply(skS).toBytes();
    },
    finalize(input, blindBytes, evaluatedBytes) {
      input = inputBytes("input", input);
      const blind2 = Fn2.fromBytes(blindBytes);
      const evalPoint = wirePoint("evaluated", evaluatedBytes);
      const unblinded = evalPoint.multiply(invertSecret(blind2)).toBytes();
      return hashInput(input, unblinded);
    },
    evaluate: (secretKey, input) => evaluate(ctxOPRF, secretKey, input)
  });
  const voprf = Object.freeze({
    generateKeyPair,
    deriveKeyPair: (seed, keyInfo) => deriveKeyPair(ctxVOPRF, seed, keyInfo),
    blind: (input, rng = randomBytes2) => blind(ctxVOPRF, input, rng),
    blindEvaluateBatch(secretKey, publicKey, blinded, rng = randomBytes2) {
      if (!Array.isArray(blinded))
        throw new Error("expected array");
      const skS = secretScalar(secretKey);
      const pkS = wirePoint("public key", publicKey);
      const blindedPoints = blinded.map((i) => wirePoint("blinded", i));
      const evaluated = blindedPoints.map((i) => i.multiply(skS));
      const proof = generateProof(ctxVOPRF, skS, pkS, blindedPoints, evaluated, rng);
      return { evaluated: evaluated.map((i) => i.toBytes()), proof };
    },
    blindEvaluate(secretKey, publicKey, blinded, rng = randomBytes2) {
      const res2 = this.blindEvaluateBatch(secretKey, publicKey, [blinded], rng);
      return { evaluated: res2.evaluated[0], proof: res2.proof };
    },
    finalizeBatch(items, publicKey, proof) {
      if (!Array.isArray(items))
        throw new Error("expected array");
      const pkS = wirePoint("public key", publicKey);
      const blindedPoints = items.map((i) => wirePoint("blinded", i.blinded));
      const evalPoints = items.map((i) => wirePoint("evaluated", i.evaluated));
      verifyProof(ctxVOPRF, pkS, blindedPoints, evalPoints, proof);
      return items.map((i, j) => {
        const input = inputBytes("input", i.input);
        const blind2 = Fn2.fromBytes(i.blind);
        const unblinded = evalPoints[j].multiply(invertSecret(blind2)).toBytes();
        return hashInput(input, unblinded);
      });
    },
    finalize(input, blind2, evaluated, blinded, publicKey, proof) {
      return this.finalizeBatch([{ input, blind: blind2, evaluated, blinded }], publicKey, proof)[0];
    },
    evaluate: (secretKey, input) => evaluate(ctxVOPRF, secretKey, input)
  });
  const poprf = (info) => {
    info = copyBytes2(inputBytes("info", info));
    const m = hashToScalarPrefixed(encode("Info", info), ctxPOPRF);
    const T = Point.BASE.multiply(m);
    return Object.freeze({
      generateKeyPair,
      deriveKeyPair: (seed, keyInfo) => deriveKeyPair(ctxPOPRF, seed, keyInfo),
      blind(input, publicKey, rng = randomBytes2) {
        input = inputBytes("input", input);
        const pkS = wirePoint("public key", publicKey);
        const tweakedKey = T.add(pkS);
        if (tweakedKey.equals(Point.ZERO))
          throw new Error("tweakedKey point at infinity");
        const blind2 = randomScalar(rng);
        const inputPoint = hashToGroup(input, ctxPOPRF);
        if (inputPoint.equals(Point.ZERO))
          throw new Error("Input point at infinity");
        const blindedPoint = inputPoint.multiply(blind2);
        return {
          blind: Fn2.toBytes(blind2),
          blinded: blindedPoint.toBytes(),
          tweakedKey: tweakedKey.toBytes()
        };
      },
      blindEvaluateBatch(secretKey, blinded, rng = randomBytes2) {
        if (!Array.isArray(blinded))
          throw new Error("expected array");
        const skS = secretScalar(secretKey);
        const t = Fn2.add(skS, m);
        const invT = invertSecret(t);
        const blindedPoints = blinded.map((i) => wirePoint("blinded", i));
        const evalPoints = blindedPoints.map((i) => i.multiply(invT));
        const tweakedKey = Point.BASE.multiply(t);
        const proof = generateProof(ctxPOPRF, t, tweakedKey, evalPoints, blindedPoints, rng);
        return { evaluated: evalPoints.map((i) => i.toBytes()), proof };
      },
      blindEvaluate(secretKey, blinded, rng = randomBytes2) {
        const res2 = this.blindEvaluateBatch(secretKey, [blinded], rng);
        return { evaluated: res2.evaluated[0], proof: res2.proof };
      },
      finalizeBatch(items, proof, tweakedKey) {
        if (!Array.isArray(items))
          throw new Error("expected array");
        const inputs = items.map((i) => inputBytes("input", i.input));
        const evalPoints = items.map((i) => wirePoint("evaluated", i.evaluated));
        verifyProof(ctxPOPRF, wirePoint("tweakedKey", tweakedKey), evalPoints, items.map((i) => wirePoint("blinded", i.blinded)), proof);
        return items.map((i, j) => {
          const blind2 = Fn2.fromBytes(i.blind);
          const point = evalPoints[j].multiply(invertSecret(blind2)).toBytes();
          return hashInput(inputs[j], info, point);
        });
      },
      finalize(input, blind2, evaluated, blinded, proof, tweakedKey) {
        return this.finalizeBatch([{ input, blind: blind2, evaluated, blinded }], proof, tweakedKey)[0];
      },
      evaluate(secretKey, input) {
        input = inputBytes("input", input);
        const skS = secretScalar(secretKey);
        const inputPoint = hashToGroup(input, ctxPOPRF);
        if (inputPoint.equals(Point.ZERO))
          throw new Error("Input point at infinity");
        const t = Fn2.add(skS, m);
        const invT = invertSecret(t);
        const unblinded = inputPoint.multiply(invT).toBytes();
        return hashInput(input, info, unblinded);
      }
    });
  };
  const res = { name, oprf, voprf, poprf, __tests: Object.freeze({ Fn: Fn2, invertSecret }) };
  return Object.freeze(res);
}
var _DST_scalarBytes;
var init_oprf = __esm({
  "../dl/node_modules/@noble/curves/abstract/oprf.js"() {
    init_utils2();
    init_curve();
    init_hash_to_curve();
    init_modular();
    /*! noble-curves - MIT License (c) 2022 Paul Miller (paulmillr.com) */
    _DST_scalarBytes = /* @__PURE__ */ asciiToBytes(_DST_scalar);
  }
});

// ../dl/node_modules/@noble/curves/ed25519.js
var ed25519_exports = {};
__export(ed25519_exports, {
  ED25519_TORSION_SUBGROUP: () => ED25519_TORSION_SUBGROUP,
  _map_to_curve_elligator2_curve25519: () => _map_to_curve_elligator2_curve25519,
  ed25519: () => ed25519,
  ed25519_FROST: () => ed25519_FROST,
  ed25519_hasher: () => ed25519_hasher,
  ed25519ctx: () => ed25519ctx,
  ed25519ph: () => ed25519ph,
  ristretto255: () => ristretto255,
  ristretto255_FROST: () => ristretto255_FROST,
  ristretto255_hasher: () => ristretto255_hasher,
  ristretto255_oprf: () => ristretto255_oprf,
  x25519: () => x25519
});
function ed25519_pow_2_252_3(x) {
  const _10n = BigInt(10), _20n = BigInt(20), _40n = BigInt(40), _80n = BigInt(80);
  const P = ed25519_CURVE_p;
  const x2 = x * x % P;
  const b2 = x2 * x % P;
  const b4 = pow2(b2, _2n4, P) * b2 % P;
  const b5 = pow2(b4, _1n6, P) * x % P;
  const b10 = pow2(b5, _5n2, P) * b5 % P;
  const b20 = pow2(b10, _10n, P) * b10 % P;
  const b40 = pow2(b20, _20n, P) * b20 % P;
  const b80 = pow2(b40, _40n, P) * b40 % P;
  const b160 = pow2(b80, _80n, P) * b80 % P;
  const b240 = pow2(b160, _80n, P) * b80 % P;
  const b250 = pow2(b240, _10n, P) * b10 % P;
  const pow_p_5_8 = pow2(b250, _2n4, P) * x % P;
  return { pow_p_5_8, b2 };
}
function adjustScalarBytes(bytes) {
  bytes[0] &= 248;
  bytes[31] &= 127;
  bytes[31] |= 64;
  return bytes;
}
function uvRatio(u, v) {
  const P = ed25519_CURVE_p;
  const v3 = mod(v * v * v, P);
  const v7 = mod(v3 * v3 * v, P);
  const pow3 = ed25519_pow_2_252_3(u * v7).pow_p_5_8;
  let x = mod(u * v3 * pow3, P);
  const vx2 = mod(v * x * x, P);
  const root1 = x;
  const root2 = mod(x * ED25519_SQRT_M1, P);
  const useRoot1 = vx2 === u;
  const useRoot2 = vx2 === mod(-u, P);
  const noRoot = vx2 === mod(-u * ED25519_SQRT_M1, P);
  if (useRoot1)
    x = root1;
  if (useRoot2 || noRoot)
    x = root2;
  if (isNegativeLE(x, P))
    x = mod(-x, P);
  return { isValid: useRoot1 || useRoot2, value: x };
}
function toMontgomery(point) {
  const { y } = point;
  return Fp.toBytes(Fp.div(_1n6 + y, _1n6 - y));
}
function toMontgomerySecret(secretKey) {
  const size = ed25519_Point.Fp.BYTES;
  abytes(secretKey, size);
  return adjustScalarBytes(sha512(secretKey.subarray(0, size))).slice(0, size);
}
function ed25519_domain(data, ctx, phflag) {
  if (ctx.length > 255)
    throw new RangeError("Context is too big");
  if (!phflag && ctx.length === 0)
    throw new RangeError("Ed25519ctx context must not be empty");
  return concatBytes(asciiToBytes("SigEd25519 no Ed25519 collisions"), new Uint8Array([phflag ? 1 : 0, ctx.length]), ctx, data);
}
function ed(opts) {
  return eddsa(ed25519_Point, sha512, Object.assign({ adjustScalarBytes, toMontgomery, toMontgomerySecret, zip215: true }, opts));
}
function _map_to_curve_elligator2_curve25519(u) {
  let tv1 = Fp.sqr(u);
  tv1 = Fp.mul(tv1, _2n4);
  let xd = Fp.add(tv1, Fp.ONE);
  let x1n = Fp.neg(ELL2_J);
  let tv2 = Fp.sqr(xd);
  let gxd = Fp.mul(tv2, xd);
  let gx1 = Fp.mul(tv1, ELL2_J);
  gx1 = Fp.mul(gx1, x1n);
  gx1 = Fp.add(gx1, tv2);
  gx1 = Fp.mul(gx1, x1n);
  let tv3 = Fp.sqr(gxd);
  tv2 = Fp.sqr(tv3);
  tv3 = Fp.mul(tv3, gxd);
  tv3 = Fp.mul(tv3, gx1);
  tv2 = Fp.mul(tv2, tv3);
  let y11 = ed25519_pow_2_252_3(tv2).pow_p_5_8;
  y11 = Fp.mul(y11, tv3);
  let y12 = Fp.mul(y11, ELL2_C3);
  tv2 = Fp.sqr(y11);
  tv2 = Fp.mul(tv2, gxd);
  let e1 = Fp.eql(tv2, gx1);
  let y1 = Fp.cmov(y12, y11, e1);
  let x2n = Fp.mul(x1n, tv1);
  let y21 = Fp.mul(y11, u);
  y21 = Fp.mul(y21, ELL2_C2);
  let y22 = Fp.mul(y21, ELL2_C3);
  let gx2 = Fp.mul(gx1, tv1);
  tv2 = Fp.sqr(y21);
  tv2 = Fp.mul(tv2, gxd);
  let e2 = Fp.eql(tv2, gx2);
  let y2 = Fp.cmov(y22, y21, e2);
  tv2 = Fp.sqr(y1);
  tv2 = Fp.mul(tv2, gxd);
  let e3 = Fp.eql(tv2, gx1);
  let xn = Fp.cmov(x2n, x1n, e3);
  let y = Fp.cmov(y2, y1, e3);
  let e4 = Fp.isOdd(y);
  y = Fp.cmov(y, Fp.neg(y), e3 !== e4);
  return { xMn: xn, xMd: xd, yMn: y, yMd: _1n6 };
}
function map_to_curve_elligator2_edwards25519(u) {
  const { xMn, xMd, yMn, yMd } = _map_to_curve_elligator2_curve25519(u);
  let xn = Fp.mul(xMn, yMd);
  xn = Fp.mul(xn, ELL2_C1_EDWARDS);
  let xd = Fp.mul(xMd, yMn);
  let yn = Fp.sub(xMn, xMd);
  let yd = Fp.add(xMn, xMd);
  let tv1 = Fp.mul(xd, yd);
  let e = Fp.eql(tv1, Fp.ZERO);
  xn = Fp.cmov(xn, Fp.ZERO, e);
  xd = Fp.cmov(xd, Fp.ONE, e);
  yn = Fp.cmov(yn, Fp.ONE, e);
  yd = Fp.cmov(yd, Fp.ONE, e);
  const [xd_inv, yd_inv] = FpInvertBatch(Fp, [xd, yd], true);
  return { x: Fp.mul(xn, xd_inv), y: Fp.mul(yn, yd_inv) };
}
function calcElligatorRistrettoMap(r0) {
  const { d } = ed25519_CURVE;
  const r = Fp.mul(Fp.mulN(SQRT_M1, r0), r0);
  const Ns = Fp.mul(Fp.addN(r, _1n6), ONE_MINUS_D_SQ);
  let c = BigInt(-1);
  const D = Fp.mul(Fp.subN(c, Fp.mulN(d, r)), Fp.add(r, d));
  let { isValid: Ns_D_is_sq, value: s } = uvRatio(Ns, D);
  let s_ = Fp.mul(s, r0);
  if (!Fp.isOdd(s_))
    s_ = Fp.neg(s_);
  if (!Ns_D_is_sq)
    s = s_;
  if (!Ns_D_is_sq)
    c = r;
  const Nt = Fp.sub(Fp.mulN(Fp.mulN(c, Fp.subN(r, _1n6)), D_MINUS_ONE_SQ), D);
  const s2 = Fp.sqrN(s);
  const W0 = Fp.mul(Fp.addN(s, s), D);
  const W1 = Fp.mul(Nt, SQRT_AD_MINUS_ONE);
  const W2 = Fp.sub(_1n6, s2);
  const W3 = Fp.add(_1n6, s2);
  return new ed25519_Point(Fp.mul(W0, W3), Fp.mul(W2, W1), Fp.mul(W1, W3), Fp.mul(W0, W2));
}
var _0n6, _1n6, _2n4, _3n2, _5n2, _8n3, ed25519_CURVE_p, ed25519_CURVE, ED25519_SQRT_M1, ed25519_Point, Fp, Fn, ed25519, ed25519ctx, ed25519ph, ed25519_FROST, x25519, ELL2_C1, ELL2_C2, ELL2_C3, ELL2_J, ELL2_C1_EDWARDS, ed25519_hasher, SQRT_M1, SQRT_AD_MINUS_ONE, INVSQRT_A_MINUS_D, ONE_MINUS_D_SQ, D_MINUS_ONE_SQ, invertSqrt, MAX_255B, bytes255ToNumberLE, __RistrettoPoint, _RistrettoPoint, ristretto255, ristretto255_hasher, ristretto255_oprf, ristretto255_FROST, ED25519_TORSION_SUBGROUP;
var init_ed25519 = __esm({
  "../dl/node_modules/@noble/curves/ed25519.js"() {
    init_sha2();
    init_utils();
    init_edwards();
    init_frost();
    init_hash_to_curve();
    init_modular();
    init_montgomery();
    init_oprf();
    init_utils2();
    /*! noble-curves - MIT License (c) 2022 Paul Miller (paulmillr.com) */
    _0n6 = /* @__PURE__ */ BigInt(0);
    _1n6 = /* @__PURE__ */ BigInt(1);
    _2n4 = /* @__PURE__ */ BigInt(2);
    _3n2 = /* @__PURE__ */ BigInt(3);
    _5n2 = /* @__PURE__ */ BigInt(5);
    _8n3 = /* @__PURE__ */ BigInt(8);
    ed25519_CURVE_p = /* @__PURE__ */ BigInt("0x7fffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffed");
    ed25519_CURVE = /* @__PURE__ */ (() => ({
      p: ed25519_CURVE_p,
      n: BigInt("0x1000000000000000000000000000000014def9dea2f79cd65812631a5cf5d3ed"),
      h: _8n3,
      a: BigInt("0x7fffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffec"),
      d: BigInt("0x52036cee2b6ffe738cc740797779e89800700a4d4141d8ab75eb4dca135978a3"),
      Gx: BigInt("0x216936d3cd6e53fec0a4e231fdd6dc5c692cc7609525a7b2c9562d608f25d51a"),
      Gy: BigInt("0x6666666666666666666666666666666666666666666666666666666666666658")
    }))();
    ED25519_SQRT_M1 = /* @__PURE__ */ BigInt("19681161376707505956807079304988542015446066515923890162744021073123829784752");
    ed25519_Point = /* @__PURE__ */ edwards(ed25519_CURVE, { uvRatio });
    Fp = /* @__PURE__ */ (() => ed25519_Point.Fp)();
    Fn = /* @__PURE__ */ (() => ed25519_Point.Fn)();
    ed25519 = /* @__PURE__ */ ed({});
    ed25519ctx = /* @__PURE__ */ ed({ domain: ed25519_domain });
    ed25519ph = /* @__PURE__ */ ed({ domain: ed25519_domain, prehash: sha512 });
    ed25519_FROST = /* @__PURE__ */ (() => createFROST({
      name: "FROST-ED25519-SHA512-v1",
      Point: ed25519_Point,
      validatePoint: (p) => {
        p.assertValidity();
        if (!p.isTorsionFree())
          throw new RangeError("bad point: not torsion-free");
      },
      hash: sha512,
      // RFC 9591 keeps H2 undecorated here for RFC 8032 compatibility. In createFROST(),
      // `H2: ''` becomes an empty DST prefix; the built-in hashToScalar fallback treats
      // that the same as omitted DST, even though custom hooks can still observe the empty bag.
      H2: ""
    }))();
    x25519 = /* @__PURE__ */ (() => {
      const P = ed25519_CURVE_p;
      const powPminus2 = (x) => {
        const { pow_p_5_8, b2 } = ed25519_pow_2_252_3(x);
        return mod(pow2(pow_p_5_8, _3n2, P) * b2, P);
      };
      return montgomery({
        P,
        type: "x25519",
        powPminus2,
        adjustScalarBytes,
        // ~3x faster fixed-base: [k]B on the birationally-equivalent Edwards curve using cached
        // base tables, mapped back via u = (1+y)/(1-y) = (Z+Y)/(Z-Y) with one Fermat inversion.
        // Same construction as libsodium's crypto_scalarmult_curve25519_base.
        scalarMultBase: (k) => {
          const kn = mod(k, ed25519_Point.Fn.ORDER);
          if (kn === _0n6)
            return _0n6;
          const p = ed25519_Point.BASE.multiply(kn);
          return mod((p.Z + p.Y) * powPminus2(mod(p.Z - p.Y, P)), P);
        }
      });
    })();
    ELL2_C1 = /* @__PURE__ */ (() => (ed25519_CURVE_p + _3n2) / _8n3)();
    ELL2_C2 = /* @__PURE__ */ (() => Fp.pow(_2n4, ELL2_C1))();
    ELL2_C3 = /* @__PURE__ */ (() => Fp.sqrt(Fp.neg(Fp.ONE)))();
    ELL2_J = /* @__PURE__ */ BigInt(486662);
    ELL2_C1_EDWARDS = /* @__PURE__ */ (() => FpSqrtEven(Fp, Fp.neg(BigInt(486664))))();
    ed25519_hasher = /* @__PURE__ */ (() => createHasher(ed25519_Point, (scalars) => map_to_curve_elligator2_edwards25519(scalars[0]), {
      DST: "edwards25519_XMD:SHA-512_ELL2_RO_",
      encodeDST: "edwards25519_XMD:SHA-512_ELL2_NU_",
      p: ed25519_CURVE_p,
      m: 1,
      k: 128,
      expand: "xmd",
      hash: sha512
    }))();
    SQRT_M1 = ED25519_SQRT_M1;
    SQRT_AD_MINUS_ONE = /* @__PURE__ */ BigInt("25063068953384623474111414158702152701244531502492656460079210482610430750235");
    INVSQRT_A_MINUS_D = /* @__PURE__ */ BigInt("54469307008909316920995813868745141605393597292927456921205312896311721017578");
    ONE_MINUS_D_SQ = /* @__PURE__ */ BigInt("1159843021668779879193775521855586647937357759715417654439879720876111806838");
    D_MINUS_ONE_SQ = /* @__PURE__ */ BigInt("40440834346308536858101042469323190826248399146238708352240133220865137265952");
    invertSqrt = (number) => uvRatio(_1n6, number);
    MAX_255B = /* @__PURE__ */ BigInt("0x7fffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff");
    bytes255ToNumberLE = (bytes) => Fp.create(bytesToNumberLE(bytes) & MAX_255B);
    __RistrettoPoint = class __RistrettoPoint extends PrimeEdwardsPoint {
      constructor(ep) {
        super(ep);
      }
      /**
       * Create one Ristretto255 point from affine Edwards coordinates.
       * This wraps the internal Edwards representative directly and is not a
       * canonical ristretto255 decoding path.
       * Use `toBytes()` / `fromBytes()` if canonical ristretto255 bytes matter.
       */
      static fromAffine(ap) {
        return new __RistrettoPoint(ed25519_Point.fromAffine(ap));
      }
      assertSame(other) {
        if (!(other instanceof __RistrettoPoint))
          throw new Error("RistrettoPoint expected");
      }
      init(ep) {
        return new __RistrettoPoint(ep);
      }
      static fromBytes(bytes) {
        abytes(bytes, 32);
        const { a, d } = ed25519_CURVE;
        const s = bytes255ToNumberLE(bytes);
        if (!equalBytes(Fp.toBytes(s), bytes) || Fp.isOdd(s))
          throw new Error("invalid ristretto255 encoding 1");
        const s2 = Fp.sqr(s);
        const u1 = Fp.add(_1n6, Fp.mulN(a, s2));
        const u2 = Fp.sub(_1n6, Fp.mulN(a, s2));
        const u1_2 = Fp.sqr(u1);
        const u2_2 = Fp.sqr(u2);
        const v = Fp.sub(Fp.mulN(Fp.mulN(a, d), u1_2), u2_2);
        const { isValid, value: I } = invertSqrt(Fp.mul(v, u2_2));
        const Dx = Fp.mul(I, u2);
        const Dy = Fp.mul(Fp.mulN(I, Dx), v);
        let x = Fp.mul(Fp.addN(s, s), Dx);
        if (Fp.isOdd(x))
          x = Fp.neg(x);
        const y = Fp.mul(u1, Dy);
        const t = Fp.mul(x, y);
        if (!isValid || Fp.isOdd(t) || Fp.is0(y))
          throw new Error("invalid ristretto255 encoding 2");
        return new __RistrettoPoint(new ed25519_Point(x, y, Fp.ONE, t));
      }
      /**
       * Converts ristretto-encoded string to ristretto point.
       * Described in [RFC9496](https://www.rfc-editor.org/rfc/rfc9496#name-decode).
       * @param hex - Ristretto-encoded 32 bytes. Not every 32-byte string is valid ristretto encoding
       */
      static fromHex(hex) {
        return __RistrettoPoint.fromBytes(hexToBytes(hex));
      }
      /**
       * Encodes ristretto point to Uint8Array.
       * Described in [RFC9496](https://www.rfc-editor.org/rfc/rfc9496#name-encode).
       */
      toBytes() {
        let { X, Y, Z, T } = this.ep;
        const u1 = Fp.mul(Fp.add(Z, Y), Fp.sub(Z, Y));
        const u2 = Fp.mul(X, Y);
        const u2sq = Fp.sqr(u2);
        const { value: invsqrt } = invertSqrt(Fp.mul(u1, u2sq));
        const D1 = Fp.mul(invsqrt, u1);
        const D2 = Fp.mul(invsqrt, u2);
        const zInv = Fp.mul(Fp.mulN(D1, D2), T);
        let D;
        if (Fp.isOdd(Fp.mul(T, zInv))) {
          let _x = Fp.mul(Y, SQRT_M1);
          let _y = Fp.mul(X, SQRT_M1);
          X = _x;
          Y = _y;
          D = Fp.mul(D1, INVSQRT_A_MINUS_D);
        } else {
          D = D2;
        }
        if (Fp.isOdd(Fp.mul(X, zInv)))
          Y = Fp.neg(Y);
        let s = Fp.mul(Fp.subN(Z, Y), D);
        if (Fp.isOdd(s))
          s = Fp.neg(s);
        return Fp.toBytes(s);
      }
      /**
       * Compares two Ristretto points.
       * Described in [RFC9496](https://www.rfc-editor.org/rfc/rfc9496#name-equals).
       */
      equals(other) {
        this.assertSame(other);
        const { X: X1, Y: Y1 } = this.ep;
        const { X: X2, Y: Y2 } = other.ep;
        const one = Fp.eql(Fp.mul(X1, Y2), Fp.mul(Y1, X2));
        const two = Fp.eql(Fp.mul(Y1, Y2), Fp.mul(X1, X2));
        return one || two;
      }
      is0() {
        return this.equals(__RistrettoPoint.ZERO);
      }
    };
    // Do NOT change syntax: the following gymnastics is done,
    // because typescript strips comments, which makes bundlers disable tree-shaking.
    // prettier-ignore
    __publicField(__RistrettoPoint, "BASE", /* @__PURE__ */ (() => new __RistrettoPoint(ed25519_Point.BASE))());
    // prettier-ignore
    __publicField(__RistrettoPoint, "ZERO", /* @__PURE__ */ (() => new __RistrettoPoint(ed25519_Point.ZERO))());
    // prettier-ignore
    __publicField(__RistrettoPoint, "Fp", /* @__PURE__ */ (() => Fp)());
    // prettier-ignore
    __publicField(__RistrettoPoint, "Fn", /* @__PURE__ */ (() => Fn)());
    _RistrettoPoint = __RistrettoPoint;
    ristretto255 = /* @__PURE__ */ (() => {
      Object.freeze(_RistrettoPoint.BASE);
      Object.freeze(_RistrettoPoint.ZERO);
      Object.freeze(_RistrettoPoint.prototype);
      Object.freeze(_RistrettoPoint);
      return Object.freeze({ Point: _RistrettoPoint });
    })();
    ristretto255_hasher = /* @__PURE__ */ Object.freeze({
      Point: _RistrettoPoint,
      /**
      * Spec: https://www.rfc-editor.org/rfc/rfc9380.html#name-hashing-to-ristretto255. Caveats:
      * * There are no test vectors
      * * encodeToCurve / mapToCurve is undefined
      * * mapToCurve would be `calcElligatorRistrettoMap(scalars[0])`, not ristretto255_map!
      * * hashToScalar is undefined too, so we just use OPRF implementation
      * * We cannot re-use 'createHasher', because ristretto255_map is different algorithm/RFC
        (os2ip -> bytes255ToNumberLE)
      * * mapToCurve == calcElligatorRistrettoMap, hashToCurve == ristretto255_map
      * * hashToScalar is undefined in RFC9380 for ristretto, so we use the OPRF
        version here. Using `bytes255ToNumblerLE` will create a different result
        if we use `bytes255ToNumberLE` as os2ip
      * * current version is closest to spec.
      */
      hashToCurve(msg, options) {
        const DST = _getDST("ristretto255_XMD:SHA-512_R255MAP_RO_", options);
        const xmd = expand_message_xmd(msg, DST, 64, sha512, _getAllowEmptyDST(options));
        return ristretto255_hasher.deriveToCurve(xmd);
      },
      hashToScalar(msg, options) {
        const DST = _getDST(_DST_scalar, options);
        const xmd = expand_message_xmd(msg, DST, 64, sha512, _getAllowEmptyDST(options));
        return Fn.create(bytesToNumberLE(xmd));
      },
      /**
       * HashToCurve-like construction based on RFC 9496 (Element Derivation).
       * Converts 64 uniform random bytes into a curve point.
       *
       * WARNING: This represents an older hash-to-curve construction from before
       * RFC 9380 was finalized.
       * It was later reused as a component in the newer
       * `hash_to_ristretto255` function defined in RFC 9380.
       */
      deriveToCurve(bytes) {
        abytes(bytes, 64);
        const r1 = bytes255ToNumberLE(bytes.subarray(0, 32));
        const R1 = calcElligatorRistrettoMap(r1);
        const r2 = bytes255ToNumberLE(bytes.subarray(32, 64));
        const R2 = calcElligatorRistrettoMap(r2);
        return new _RistrettoPoint(R1.add(R2));
      }
    });
    ristretto255_oprf = /* @__PURE__ */ (() => createOPRF({
      name: "ristretto255-SHA512",
      Point: _RistrettoPoint,
      hash: sha512,
      hashToGroup: ristretto255_hasher.hashToCurve,
      hashToScalar: ristretto255_hasher.hashToScalar
    }))();
    ristretto255_FROST = /* @__PURE__ */ (() => createFROST({
      name: "FROST-RISTRETTO255-SHA512-v1",
      Point: _RistrettoPoint,
      hash: sha512
    }))();
    ED25519_TORSION_SUBGROUP = /* @__PURE__ */ Object.freeze([
      "0100000000000000000000000000000000000000000000000000000000000000",
      "c7176a703d4dd84fba3c0b760d10670f2a2053fa2c39ccc64ec7fd7792ac037a",
      "0000000000000000000000000000000000000000000000000000000000000080",
      "26e8958fc2b227b045c3f489f2ef98f0d5dfac05d3c63339b13802886d53fc05",
      "ecffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff7f",
      "26e8958fc2b227b045c3f489f2ef98f0d5dfac05d3c63339b13802886d53fc85",
      "0000000000000000000000000000000000000000000000000000000000000000",
      "c7176a703d4dd84fba3c0b760d10670f2a2053fa2c39ccc64ec7fd7792ac03fa"
    ]);
  }
});

// ../dl/node_modules/@noble/ciphers/utils.js
function isBytes3(a) {
  return a instanceof Uint8Array || ArrayBuffer.isView(a) && a.constructor.name === "Uint8Array" && "BYTES_PER_ELEMENT" in a && a.BYTES_PER_ELEMENT === 1;
}
function abool3(value, title = "") {
  if (typeof value !== "boolean")
    throw new TypeError(atitle3(title) + "expected boolean, got type=" + typeof value);
  return value;
}
function anumber3(n, title = "") {
  if (typeof n !== "number")
    throw new TypeError(atitle3(title) + "expected number, got " + typeof n);
  if (!Number.isSafeInteger(n) || n < 0)
    throw new RangeError(atitle3(title) + "expected integer >= 0, got " + n);
  return n;
}
function abytes3(value, length, title = "") {
  if (isBytes3(value) && (length === void 0 || value.length === length))
    return value;
  if (length !== void 0)
    anumber3(length, "length");
  const bytes = isBytes3(value);
  const ofLen = length !== void 0 ? ` of length ${length}` : "";
  const got = bytes ? `length=${value.length}` : `type=${typeof value}`;
  const message = atitle3(title) + "expected Uint8Array" + ofLen + ", got " + got;
  if (!bytes)
    throw new TypeError(message);
  throw new RangeError(message);
}
function u322(arr) {
  return new Uint32Array(arr.buffer, arr.byteOffset, Math.floor(arr.byteLength / 4));
}
function clean2(...arrays) {
  for (let i = 0; i < arrays.length; i++) {
    arrays[i].fill(0);
  }
}
function byteSwap2(word) {
  return word << 24 & 4278190080 | word << 8 & 16711680 | word >>> 8 & 65280 | word >>> 24 & 255;
}
function byteSwap322(arr) {
  for (let i = 0; i < arr.length; i++) {
    arr[i] = byteSwap2(arr[i]);
  }
  return arr;
}
function overlapBytes(a, b) {
  if (!a.byteLength || !b.byteLength)
    return false;
  return a.buffer === b.buffer && // best we can do, may fail with an obscure Proxy
  a.byteOffset < b.byteOffset + b.byteLength && // a starts before b end
  b.byteOffset < a.byteOffset + a.byteLength;
}
function complexOverlapBytes(input, output) {
  if (overlapBytes(input, output) && input.byteOffset < output.byteOffset)
    throw new RangeError("complex overlap of input and output is not supported");
}
function equalBytes2(a, b) {
  a = abytes3(a);
  b = abytes3(b);
  if (a.length !== b.length)
    return false;
  let diff = 0;
  for (let i = 0; i < a.length; i++)
    diff |= a[i] ^ b[i];
  return diff === 0;
}
function _checkExtraAAD(args, withAAD, start = 0) {
  for (let i = start; i < args.length; i++) {
    if (isBytes3(args[i]))
      throw new TypeError(withAAD ? "AAD expected as a single argument" : "AAD not supported");
  }
}
function _consumeEncryption(consumed) {
  if (!consumed)
    return true;
  const error = new Error("cannot encrypt() twice with same key + nonce");
  Object.defineProperty(error, "code", { value: "ERR_CIPHER_ENCRYPT_TWICE" });
  throw error;
}
function getOutput(expectedLength, out, onlyAligned = true) {
  anumber3(expectedLength, "expectedLength");
  abool3(onlyAligned, "onlyAligned");
  if (out === void 0)
    return new Uint8Array(expectedLength);
  abytes3(out, expectedLength, "output");
  if (onlyAligned && !isAligned32(out))
    throw new Error("invalid output, must be aligned");
  return out;
}
function isAligned32(bytes) {
  return bytes.byteOffset % 4 === 0;
}
function copyBytes3(bytes) {
  abytes3(bytes);
  const res = new Uint8Array(bytes.length);
  res.set(bytes);
  return res;
}
function randomBytes3(bytesLength = 32) {
  anumber3(bytesLength, "bytesLength");
  const cr = typeof globalThis === "object" ? globalThis.crypto : null;
  if (typeof cr?.getRandomValues !== "function")
    throw new Error("crypto.getRandomValues must be defined");
  if (bytesLength > 65536)
    throw new RangeError(`"bytesLength" expected <= 65536, got ${bytesLength}`);
  return cr.getRandomValues(new Uint8Array(bytesLength));
}
var atitle3, isLE2, swap32IfBE2, wrapCipher;
var init_utils3 = __esm({
  "../dl/node_modules/@noble/ciphers/utils.js"() {
    /*! noble-ciphers - MIT License (c) 2023 Paul Miller (paulmillr.com) */
    atitle3 = (title) => title ? `"${title}" ` : "";
    isLE2 = /* @__PURE__ */ (() => new Uint8Array(new Uint32Array([287454020]).buffer)[0] === 68)();
    swap32IfBE2 = isLE2 ? (u) => u : byteSwap322;
    wrapCipher = /* @__NO_SIDE_EFFECTS__ */ (params, constructor) => {
      function wrappedCipher(key, ...args) {
        abytes3(key, void 0, "key");
        if (params.nonceLength !== void 0) {
          const nonce = args[0];
          abytes3(nonce, params.varSizeNonce ? void 0 : params.nonceLength, "nonce");
          args[0] = copyBytes3(nonce);
        }
        const tagl = params.tagLength;
        const aadStart = params.nonceLength !== void 0 ? 1 : 0;
        if (!params.withAAD)
          _checkExtraAAD(args, false, aadStart);
        if (params.withAAD && args[aadStart] !== void 0)
          abytes3(args[aadStart], void 0, "AAD");
        const cipher = constructor(key, ...args);
        const checkOutput = (fnLength, output) => {
          if (output !== void 0) {
            if (fnLength !== 2)
              throw new TypeError("cipher output not supported");
            abytes3(output, void 0, "output");
          }
        };
        let consumed = false;
        const wrCipher = {
          encrypt(data, output) {
            consumed = _consumeEncryption(consumed);
            abytes3(data, void 0, "data");
            checkOutput(cipher.encrypt.length, output);
            return cipher.encrypt(data, output);
          },
          decrypt(data, output) {
            abytes3(data, void 0, "data");
            if (tagl && data.length < tagl)
              throw new Error('"ciphertext" expected length >= tagLength=' + tagl);
            checkOutput(cipher.decrypt.length, output);
            return cipher.decrypt(data, output);
          }
        };
        return wrCipher;
      }
      Object.assign(wrappedCipher, params);
      return wrappedCipher;
    };
  }
});

// ../dl/node_modules/@noble/ciphers/_arx.js
function rotl(a, b) {
  return a << b | a >>> 32 - b;
}
function runCipher(core, sigma, key, nonce, data, output, counter, rounds) {
  const len = data.length;
  const block = new Uint8Array(BLOCK_LEN);
  const b32 = u322(block);
  const isAligned = isLE2 && isAligned32(data) && isAligned32(output);
  const d32 = isAligned ? u322(data) : U32_EMPTY;
  const o32 = isAligned ? u322(output) : U32_EMPTY;
  for (let pos = 0; pos < len; counter++) {
    core(sigma, key, nonce, b32, counter, rounds);
    if (!isLE2)
      swap32IfBE2(b32);
    if (counter >= MAX_COUNTER)
      throw new Error("arx: counter overflow");
    const take = Math.min(BLOCK_LEN, len - pos);
    if (isAligned && take === BLOCK_LEN) {
      const pos32 = pos / 4;
      for (let j = 0, posj; j < BLOCK_LEN32; j++) {
        posj = pos32 + j;
        o32[posj] = d32[posj] ^ b32[j];
      }
      pos += BLOCK_LEN;
      continue;
    }
    for (let j = 0, posj; j < take; j++) {
      posj = pos + j;
      output[posj] = data[posj] ^ block[j];
    }
    pos += take;
  }
}
function _createCipher(core, allowShortKeys = false, extendNonceFn, counterLength = 8, counterRight = false, rounds = 20) {
  return (key, nonce, data, output, counter = 0) => {
    abytes3(key, void 0, "key");
    abytes3(nonce, void 0, "nonce");
    abytes3(data, void 0, "data");
    const len = data.length;
    const hasOutput = output !== void 0;
    output = getOutput(len, output, false);
    if (hasOutput)
      complexOverlapBytes(data, output);
    anumber3(counter);
    if (counter < 0 || counter >= MAX_COUNTER)
      throw new Error("arx: counter overflow");
    const toClean = [];
    let l = key.length;
    let k;
    let sigma;
    if (l === 32) {
      toClean.push(k = copyBytes3(key));
      sigma = sigma32_32;
    } else if (l === 16 && allowShortKeys) {
      k = new Uint8Array(32);
      k.set(key);
      k.set(key, 16);
      sigma = sigma16_32;
      toClean.push(k);
    } else {
      abytes3(key, 32, "arx key");
      return output;
    }
    if (!isLE2 || !isAligned32(nonce) || hasOutput && overlapBytes(nonce, output))
      toClean.push(nonce = copyBytes3(nonce));
    let k32 = u322(k);
    if (extendNonceFn) {
      if (nonce.length !== 24)
        throw new Error("arx: extended nonce must be 24 bytes");
      const n16 = nonce.subarray(0, 16);
      if (isLE2)
        extendNonceFn(sigma, k32, u322(n16), k32);
      else {
        const sigmaRaw = swap32IfBE2(Uint32Array.from(sigma));
        extendNonceFn(sigmaRaw, k32, u322(n16), k32);
        clean2(sigmaRaw);
        swap32IfBE2(k32);
      }
      nonce = nonce.subarray(16);
    } else if (!isLE2)
      swap32IfBE2(k32);
    const nonceNcLen = 16 - counterLength;
    if (nonceNcLen !== nonce.length)
      throw new Error(`arx: nonce must be ${nonceNcLen} or 16 bytes`);
    if (nonceNcLen !== 12) {
      const nc = new Uint8Array(12);
      nc.set(nonce, counterRight ? 0 : 12 - nonce.length);
      nonce = nc;
      toClean.push(nonce);
    }
    const n32 = swap32IfBE2(u322(nonce));
    try {
      runCipher(core, sigma, k32, n32, data, output, counter, rounds);
      return output;
    } finally {
      clean2(...toClean);
    }
  };
}
function _getPoly1305Output(length, output, key, nonce, AAD) {
  const out = getOutput(length, output, false);
  if (output && (overlapBytes(out, key) || overlapBytes(out, nonce)))
    throw new RangeError("output overlapping key or nonce is not supported");
  if (output && AAD && overlapBytes(out, AAD))
    throw new RangeError("output overlapping AAD is not supported");
  return out;
}
var sigma16_32, sigma32_32, BLOCK_LEN, BLOCK_LEN32, MAX_COUNTER, U32_EMPTY, _XorStreamPRG, createPRG;
var init_arx = __esm({
  "../dl/node_modules/@noble/ciphers/_arx.js"() {
    init_utils3();
    sigma16_32 = /* @__PURE__ */ Uint32Array.of(1634760805, 824206446, 2036477238, 1797285236);
    sigma32_32 = /* @__PURE__ */ Uint32Array.of(1634760805, 857760878, 2036477234, 1797285236);
    BLOCK_LEN = 64;
    BLOCK_LEN32 = 16;
    MAX_COUNTER = 4294967295;
    U32_EMPTY = /* @__PURE__ */ Uint32Array.of();
    _XorStreamPRG = class __XorStreamPRG {
      constructor(cipher, blockLen, keyLen, nonceLen, seed, personalization) {
        __publicField(this, "blockLen");
        __publicField(this, "keyLen");
        __publicField(this, "nonceLen");
        __publicField(this, "state");
        __publicField(this, "buf");
        __publicField(this, "key");
        __publicField(this, "nonce");
        __publicField(this, "pos");
        __publicField(this, "ctr");
        __publicField(this, "cipher");
        __publicField(this, "destroyed", false);
        if (isBytes3(personalization))
          throw new TypeError("personalization not supported");
        this.cipher = cipher;
        this.blockLen = blockLen;
        this.keyLen = keyLen;
        this.nonceLen = nonceLen;
        this.state = new Uint8Array(this.keyLen + this.nonceLen);
        this.reseed(seed);
        this.ctr = 0;
        this.pos = this.blockLen;
        this.buf = new Uint8Array(this.blockLen);
        this.key = this.state.subarray(0, this.keyLen);
        this.nonce = this.state.subarray(this.keyLen);
      }
      reseed(seed) {
        abytes3(seed, void 0, "seed");
        if (!seed || seed.length === 0)
          throw new Error("entropy required");
        for (let i = 0; i < seed.length; i++)
          this.state[i % this.state.length] ^= seed[i];
        this.ctr = 0;
        this.pos = this.blockLen;
      }
      addEntropy(seed, info) {
        if (this.destroyed)
          throw new Error("cannot use destroyed PRG");
        if (isBytes3(info))
          throw new TypeError("info not supported");
        abytes3(seed, void 0, "seed");
        if (seed.length === 0)
          throw new Error("entropy required");
        this.state.set(this.randomBytes(this.state.length));
        this.reseed(seed);
      }
      randomBytes(len, info) {
        if (this.destroyed)
          throw new Error("cannot use destroyed PRG");
        if (isBytes3(info))
          throw new TypeError("info not supported");
        anumber3(len);
        if (len === 0)
          return new Uint8Array(0);
        const avail = this.pos < this.blockLen ? this.blockLen - this.pos : 0;
        const blocks = Math.ceil(Math.max(0, len - avail) / this.blockLen);
        if (blocks > 0 && this.ctr > MAX_COUNTER - blocks)
          throw new Error("arx: counter overflow");
        const out = new Uint8Array(len);
        let outPos = 0;
        if (this.pos < this.blockLen) {
          const take = Math.min(len, this.blockLen - this.pos);
          out.set(this.buf.subarray(this.pos, this.pos + take), 0);
          this.pos += take;
          outPos += take;
          if (outPos === len)
            return out;
        }
        const full = Math.floor((len - outPos) / this.blockLen);
        if (full > 0) {
          const blockBytes = full * this.blockLen;
          const b = out.subarray(outPos, outPos + blockBytes);
          this.cipher(this.key, this.nonce, b, b, this.ctr);
          this.ctr += full;
          outPos += blockBytes;
        }
        const left = len - outPos;
        if (left > 0) {
          this.buf.fill(0);
          this.cipher(this.key, this.nonce, this.buf, this.buf, this.ctr++);
          out.set(this.buf.subarray(0, left), outPos);
          this.pos = left;
        }
        return out;
      }
      // Clone seeds the new instance from this stream, so the source PRG advances too.
      clone() {
        if (this.destroyed)
          throw new Error("cannot use destroyed PRG");
        return new __XorStreamPRG(this.cipher, this.blockLen, this.keyLen, this.nonceLen, this.randomBytes(this.state.length));
      }
      // Zeroes the current state, leftover buffer, and marks the instance destroyed.
      // The instance fails closed: any later randomBytes()/addEntropy()/clone() throws instead
      // of silently continuing from zero key||nonce state (which would yield predictable output).
      clean() {
        this.pos = 0;
        this.ctr = 0;
        this.buf.fill(0);
        this.state.fill(0);
        this.destroyed = true;
      }
    };
    createPRG = (cipher, blockLen, keyLen, nonceLen) => {
      anumber3(blockLen, "blockLen");
      anumber3(keyLen, "keyLen");
      anumber3(nonceLen, "nonceLen");
      return (seed = randomBytes3(32), personalization) => new _XorStreamPRG(cipher, blockLen, keyLen, nonceLen, seed, personalization);
    };
  }
});

// ../dl/node_modules/@noble/ciphers/_poly1305.js
function polyCarryFold(st, off) {
  let c = 0;
  for (let i = 0; i < 5; i++) {
    const v = st[off + i] + c;
    c = Math.floor(v * INV_22);
    st[off + i] = v - c * TWO_22;
  }
  let h5 = st[off + 5] + c;
  c = Math.floor(h5 / 1048576);
  st[off + 5] = h5 - c * 1048576;
  let h0 = st[off] + c * 5;
  c = Math.floor(h0 * INV_22);
  st[off] = h0 - c * TWO_22;
  for (let i = 1; i < 5; i++) {
    const v = st[off + i] + c;
    c = v >>> 22;
    st[off + i] = v & 4194303;
  }
  h5 = st[off + 5] + c;
  c = h5 >>> 20;
  st[off + 5] = h5 & 1048575;
  h0 = st[off] + c * 5;
  c = h0 >>> 22;
  st[off] = h0 & 4194303;
  st[off + 1] += c;
}
function _polyInitR2(st) {
  const r0 = st[6];
  const r1 = st[7];
  const r2 = st[8];
  const r3 = st[9];
  const r4 = st[10];
  const r5 = st[11];
  const s1 = 20 * r1;
  const s2 = 20 * r2;
  const s3 = 20 * r3;
  const s4 = 20 * r4;
  const s5 = 20 * r5;
  st[12] = r0 * r0 + r1 * s5 + r2 * s4 + r3 * s3 + r4 * s2 + r5 * s1;
  st[13] = r0 * r1 + r1 * r0 + r2 * s5 + r3 * s4 + r4 * s3 + r5 * s2;
  st[14] = r0 * r2 + r1 * r1 + r2 * r0 + r3 * s5 + r4 * s4 + r5 * s3;
  st[15] = r0 * r3 + r1 * r2 + r2 * r1 + r3 * r0 + r4 * s5 + r5 * s4;
  st[16] = r0 * r4 + r1 * r3 + r2 * r2 + r3 * r1 + r4 * r0 + r5 * s5;
  st[17] = r0 * r5 + r1 * r4 + r2 * r3 + r3 * r2 + r4 * r1 + r5 * r0;
  polyCarryFold(st, 12);
}
function _polyBlocks2Way(st, m32, n32) {
  let h0 = st[0];
  let h1 = st[1];
  let h2 = st[2];
  let h3 = st[3];
  let h4 = st[4];
  let h5 = st[5];
  const r0 = st[6];
  const r1 = st[7];
  const r2 = st[8];
  const r3 = st[9];
  const r4 = st[10];
  const r5 = st[11];
  const q0 = st[12];
  const q1 = st[13];
  const q2 = st[14];
  const q3 = st[15];
  const q4 = st[16];
  const q5 = st[17];
  const s1 = 20 * r1;
  const s2 = 20 * r2;
  const s3 = 20 * r3;
  const s4 = 20 * r4;
  const s5 = 20 * r5;
  const p1 = 20 * q1;
  const p2 = 20 * q2;
  const p3 = 20 * q3;
  const p4 = 20 * q4;
  const p5 = 20 * q5;
  for (let i = 0; i < n32; i += 8) {
    const a0 = m32[i];
    const a1 = m32[i + 1];
    const a2 = m32[i + 2];
    const a3 = m32[i + 3];
    const b0 = m32[i + 4];
    const b1 = m32[i + 5];
    const b2 = m32[i + 6];
    const b3 = m32[i + 7];
    h0 += a0 & 4194303;
    h1 += (a0 >>> 22 | a1 << 10) & 4194303;
    h2 += (a1 >>> 12 | a2 << 20) & 4194303;
    h3 += a2 >>> 2 & 4194303;
    h4 += (a2 >>> 24 | a3 << 8) & 4194303;
    h5 += a3 >>> 14 | 262144;
    const m0 = b0 & 4194303;
    const m1 = (b0 >>> 22 | b1 << 10) & 4194303;
    const m2 = (b1 >>> 12 | b2 << 20) & 4194303;
    const m3 = b2 >>> 2 & 4194303;
    const m4 = (b2 >>> 24 | b3 << 8) & 4194303;
    const m5 = b3 >>> 14 | 262144;
    const d0 = h0 * q0 + h1 * p5 + h2 * p4 + h3 * p3 + h4 * p2 + h5 * p1 + m0 * r0 + m1 * s5 + m2 * s4 + m3 * s3 + m4 * s2 + m5 * s1;
    const d1 = h0 * q1 + h1 * q0 + h2 * p5 + h3 * p4 + h4 * p3 + h5 * p2 + m0 * r1 + m1 * r0 + m2 * s5 + m3 * s4 + m4 * s3 + m5 * s2;
    const d2 = h0 * q2 + h1 * q1 + h2 * q0 + h3 * p5 + h4 * p4 + h5 * p3 + m0 * r2 + m1 * r1 + m2 * r0 + m3 * s5 + m4 * s4 + m5 * s3;
    const d3 = h0 * q3 + h1 * q2 + h2 * q1 + h3 * q0 + h4 * p5 + h5 * p4 + m0 * r3 + m1 * r2 + m2 * r1 + m3 * r0 + m4 * s5 + m5 * s4;
    const d4 = h0 * q4 + h1 * q3 + h2 * q2 + h3 * q1 + h4 * q0 + h5 * p5 + m0 * r4 + m1 * r3 + m2 * r2 + m3 * r1 + m4 * r0 + m5 * s5;
    const d5 = h0 * q5 + h1 * q4 + h2 * q3 + h3 * q2 + h4 * q1 + h5 * q0 + m0 * r5 + m1 * r4 + m2 * r3 + m3 * r2 + m4 * r1 + m5 * r0;
    const c0 = d0 * INV_22 | 0;
    const c1 = d1 * INV_22 | 0;
    const c2 = d2 * INV_22 | 0;
    const c3 = d3 * INV_22 | 0;
    const c4 = d4 * INV_22 | 0;
    const c5 = d5 * INV_22 | 0;
    const t0 = (d0 & 4194303) + c5 * 20;
    const t1 = (d1 & 4194303) + c0;
    const t2 = (d2 & 4194303) + c1;
    const t3 = (d3 & 4194303) + c2;
    const t4 = (d4 & 4194303) + c3;
    const t5 = (d5 & 4194303) + c4;
    h0 = (t0 & 4194303) + (t5 >>> 22) * 20;
    h1 = (t1 & 4194303) + (t0 >>> 22);
    h2 = (t2 & 4194303) + (t1 >>> 22);
    h3 = (t3 & 4194303) + (t2 >>> 22);
    h4 = (t4 & 4194303) + (t3 >>> 22);
    h5 = (t5 & 4194303) + (t4 >>> 22);
  }
  st[0] = h0;
  st[1] = h1;
  st[2] = h2;
  st[3] = h3;
  st[4] = h4;
  st[5] = h5;
}
function _polyStep1(st, w0, w1, w2, w3, hibit = 262144) {
  const r0 = st[6];
  const r1 = st[7];
  const r2 = st[8];
  const r3 = st[9];
  const r4 = st[10];
  const r5 = st[11];
  const s1 = 20 * r1;
  const s2 = 20 * r2;
  const s3 = 20 * r3;
  const s4 = 20 * r4;
  const s5 = 20 * r5;
  const h0 = st[0] + (w0 & 4194303);
  const h1 = st[1] + ((w0 >>> 22 | w1 << 10) & 4194303);
  const h2 = st[2] + ((w1 >>> 12 | w2 << 20) & 4194303);
  const h3 = st[3] + (w2 >>> 2 & 4194303);
  const h4 = st[4] + ((w2 >>> 24 | w3 << 8) & 4194303);
  const h5 = st[5] + (w3 >>> 14 | hibit);
  const d0 = h0 * r0 + h1 * s5 + h2 * s4 + h3 * s3 + h4 * s2 + h5 * s1;
  const d1 = h0 * r1 + h1 * r0 + h2 * s5 + h3 * s4 + h4 * s3 + h5 * s2;
  const d2 = h0 * r2 + h1 * r1 + h2 * r0 + h3 * s5 + h4 * s4 + h5 * s3;
  const d3 = h0 * r3 + h1 * r2 + h2 * r1 + h3 * r0 + h4 * s5 + h5 * s4;
  const d4 = h0 * r4 + h1 * r3 + h2 * r2 + h3 * r1 + h4 * r0 + h5 * s5;
  const d5 = h0 * r5 + h1 * r4 + h2 * r3 + h3 * r2 + h4 * r1 + h5 * r0;
  const c0 = d0 * INV_22 | 0;
  const c1 = d1 * INV_22 | 0;
  const c2 = d2 * INV_22 | 0;
  const c3 = d3 * INV_22 | 0;
  const c4 = d4 * INV_22 | 0;
  const c5 = d5 * INV_22 | 0;
  const t0 = (d0 & 4194303) + c5 * 20;
  const t1 = (d1 & 4194303) + c0;
  const t2 = (d2 & 4194303) + c1;
  const t3 = (d3 & 4194303) + c2;
  const t4 = (d4 & 4194303) + c3;
  const t5 = (d5 & 4194303) + c4;
  st[0] = (t0 & 4194303) + (t5 >>> 22) * 20;
  st[1] = (t1 & 4194303) + (t0 >>> 22);
  st[2] = (t2 & 4194303) + (t1 >>> 22);
  st[3] = (t3 & 4194303) + (t2 >>> 22);
  st[4] = (t4 & 4194303) + (t3 >>> 22);
  st[5] = (t5 & 4194303) + (t4 >>> 22);
}
function _polyInitKey(st, k0, k1, k2, k3, wantR2) {
  k0 &= 268435455;
  k1 &= 268435452;
  k2 &= 268435452;
  k3 &= 268435452;
  st.fill(0, 0, 6);
  st[6] = k0 & 4194303;
  st[7] = (k0 >>> 22 | k1 << 10) & 4194303;
  st[8] = (k1 >>> 12 | k2 << 20) & 4194303;
  st[9] = k2 >>> 2 & 4194303;
  st[10] = (k2 >>> 24 | k3 << 8) & 4194303;
  st[11] = k3 >>> 14;
  if (wantR2)
    _polyInitR2(st);
}
function _polyFinalize(st, pad, out, off) {
  polyCarryFold(st, 0);
  let h0 = st[0];
  let h1 = st[1];
  let h2 = st[2];
  let h3 = st[3];
  let h4 = st[4];
  let h5 = st[5];
  let g0 = h0 + 5;
  let c = g0 >>> 22;
  g0 &= 4194303;
  let g1 = h1 + c;
  c = g1 >>> 22;
  g1 &= 4194303;
  let g2 = h2 + c;
  c = g2 >>> 22;
  g2 &= 4194303;
  let g3 = h3 + c;
  c = g3 >>> 22;
  g3 &= 4194303;
  let g4 = h4 + c;
  c = g4 >>> 22;
  g4 &= 4194303;
  let g5 = h5 + c;
  c = g5 >>> 20;
  g5 &= 1048575;
  const mask = -c;
  const nmask = ~mask;
  h0 = h0 & nmask | g0 & mask;
  h1 = h1 & nmask | g1 & mask;
  h2 = h2 & nmask | g2 & mask;
  h3 = h3 & nmask | g3 & mask;
  h4 = h4 & nmask | g4 & mask;
  h5 = h5 & nmask | g5 & mask;
  let f = 0;
  for (let i = 0; i < 4; i++) {
    const oi = i === 0 ? (h0 | h1 << 22) >>> 0 : i === 1 ? (h1 >>> 10 | h2 << 12) >>> 0 : i === 2 ? (h2 >>> 20 | h3 << 2 | h4 << 24) >>> 0 : (h4 >>> 8 | h5 << 14) >>> 0;
    f = oi + pad[i] + Math.floor(f * INV_32);
    const w = f | 0;
    out[off + i * 4] = w;
    out[off + i * 4 + 1] = w >>> 8;
    out[off + i * 4 + 2] = w >>> 16;
    out[off + i * 4 + 3] = w >>> 24;
  }
}
var TWO_22, INV_22, INV_32;
var init_poly1305 = __esm({
  "../dl/node_modules/@noble/ciphers/_poly1305.js"() {
    TWO_22 = 4194304;
    INV_22 = 1 / 4194304;
    INV_32 = 1 / 4294967296;
  }
});

// ../dl/node_modules/@noble/ciphers/chacha.js
var chacha_exports = {};
__export(chacha_exports, {
  __TESTS: () => __TESTS,
  _poly1305_aead: () => _poly1305_aead,
  chacha12: () => chacha12,
  chacha20: () => chacha20,
  chacha20orig: () => chacha20orig,
  chacha20poly1305: () => chacha20poly1305,
  chacha8: () => chacha8,
  hchacha: () => hchacha,
  rngChacha20: () => rngChacha20,
  rngChacha8: () => rngChacha8,
  xchacha20: () => xchacha20,
  xchacha20poly1305: () => xchacha20poly1305
});
function chachaCore(s, k, n, out, cnt, rounds = 20) {
  let y00 = s[0], y01 = s[1], y02 = s[2], y03 = s[3], y04 = k[0], y05 = k[1], y06 = k[2], y07 = k[3], y08 = k[4], y09 = k[5], y10 = k[6], y11 = k[7], y12 = cnt, y13 = n[0], y14 = n[1], y15 = n[2];
  let x00 = y00, x01 = y01, x02 = y02, x03 = y03, x04 = y04, x05 = y05, x06 = y06, x07 = y07, x08 = y08, x09 = y09, x10 = y10, x11 = y11, x12 = y12, x13 = y13, x14 = y14, x15 = y15;
  for (let r = 0; r < rounds; r += 2) {
    x00 = x00 + x04 | 0;
    x12 = rotl(x12 ^ x00, 16);
    x08 = x08 + x12 | 0;
    x04 = rotl(x04 ^ x08, 12);
    x00 = x00 + x04 | 0;
    x12 = rotl(x12 ^ x00, 8);
    x08 = x08 + x12 | 0;
    x04 = rotl(x04 ^ x08, 7);
    x01 = x01 + x05 | 0;
    x13 = rotl(x13 ^ x01, 16);
    x09 = x09 + x13 | 0;
    x05 = rotl(x05 ^ x09, 12);
    x01 = x01 + x05 | 0;
    x13 = rotl(x13 ^ x01, 8);
    x09 = x09 + x13 | 0;
    x05 = rotl(x05 ^ x09, 7);
    x02 = x02 + x06 | 0;
    x14 = rotl(x14 ^ x02, 16);
    x10 = x10 + x14 | 0;
    x06 = rotl(x06 ^ x10, 12);
    x02 = x02 + x06 | 0;
    x14 = rotl(x14 ^ x02, 8);
    x10 = x10 + x14 | 0;
    x06 = rotl(x06 ^ x10, 7);
    x03 = x03 + x07 | 0;
    x15 = rotl(x15 ^ x03, 16);
    x11 = x11 + x15 | 0;
    x07 = rotl(x07 ^ x11, 12);
    x03 = x03 + x07 | 0;
    x15 = rotl(x15 ^ x03, 8);
    x11 = x11 + x15 | 0;
    x07 = rotl(x07 ^ x11, 7);
    x00 = x00 + x05 | 0;
    x15 = rotl(x15 ^ x00, 16);
    x10 = x10 + x15 | 0;
    x05 = rotl(x05 ^ x10, 12);
    x00 = x00 + x05 | 0;
    x15 = rotl(x15 ^ x00, 8);
    x10 = x10 + x15 | 0;
    x05 = rotl(x05 ^ x10, 7);
    x01 = x01 + x06 | 0;
    x12 = rotl(x12 ^ x01, 16);
    x11 = x11 + x12 | 0;
    x06 = rotl(x06 ^ x11, 12);
    x01 = x01 + x06 | 0;
    x12 = rotl(x12 ^ x01, 8);
    x11 = x11 + x12 | 0;
    x06 = rotl(x06 ^ x11, 7);
    x02 = x02 + x07 | 0;
    x13 = rotl(x13 ^ x02, 16);
    x08 = x08 + x13 | 0;
    x07 = rotl(x07 ^ x08, 12);
    x02 = x02 + x07 | 0;
    x13 = rotl(x13 ^ x02, 8);
    x08 = x08 + x13 | 0;
    x07 = rotl(x07 ^ x08, 7);
    x03 = x03 + x04 | 0;
    x14 = rotl(x14 ^ x03, 16);
    x09 = x09 + x14 | 0;
    x04 = rotl(x04 ^ x09, 12);
    x03 = x03 + x04 | 0;
    x14 = rotl(x14 ^ x03, 8);
    x09 = x09 + x14 | 0;
    x04 = rotl(x04 ^ x09, 7);
  }
  let oi = 0;
  out[oi++] = y00 + x00 | 0;
  out[oi++] = y01 + x01 | 0;
  out[oi++] = y02 + x02 | 0;
  out[oi++] = y03 + x03 | 0;
  out[oi++] = y04 + x04 | 0;
  out[oi++] = y05 + x05 | 0;
  out[oi++] = y06 + x06 | 0;
  out[oi++] = y07 + x07 | 0;
  out[oi++] = y08 + x08 | 0;
  out[oi++] = y09 + x09 | 0;
  out[oi++] = y10 + x10 | 0;
  out[oi++] = y11 + x11 | 0;
  out[oi++] = y12 + x12 | 0;
  out[oi++] = y13 + x13 | 0;
  out[oi++] = y14 + x14 | 0;
  out[oi++] = y15 + x15 | 0;
}
function hchacha(s, k, i, out) {
  const s2 = isLE2 ? s : swap32IfBE2(s.slice(0, 4));
  const k2 = isLE2 ? k : swap32IfBE2(k.slice(0, 8));
  const i2 = isLE2 ? i : swap32IfBE2(i.slice(0, 4));
  const t = new Uint32Array(16);
  chachaCore(s2, k2, i2.subarray(1), t, i2[0]);
  t[0] -= s2[0];
  t[1] -= s2[1];
  t[2] -= s2[2];
  t[3] -= s2[3];
  t[12] -= i2[0];
  t[13] -= i2[1];
  t[14] -= i2[2];
  t[15] -= i2[3];
  let oi = 0;
  out[oi++] = t[0];
  out[oi++] = t[1];
  out[oi++] = t[2];
  out[oi++] = t[3];
  out[oi++] = t[12];
  out[oi++] = t[13];
  out[oi++] = t[14];
  out[oi++] = t[15];
  swap32IfBE2(out);
  if (!isLE2)
    clean2(s2, k2, i2);
  clean2(t);
}
function i32le(b, i) {
  return b[i] | b[i + 1] << 8 | b[i + 2] << 16 | b[i + 3] << 24;
}
function checkAeadLength(len) {
  if (len > MAX_AEAD_LENGTH)
    throw new Error("arx: counter overflow");
}
function loadAeadKeyNonce(key, nonce, isX) {
  if (key.length !== 32)
    abytes3(key, 32, "arx key");
  for (let i = 0; i < 8; i++)
    AEAD_K[i] = i32le(key, i * 4);
  if (isX) {
    if (nonce.length !== 24)
      throw new Error("arx: extended nonce must be 24 bytes");
    for (let i = 0; i < 4; i++)
      AEAD_I[i] = i32le(nonce, i * 4);
    chachaCore(SIGMA32, AEAD_K, AEAD_I1, BLK_U32, AEAD_I[0]);
    AEAD_K[0] = BLK_U32[0] - SIGMA32[0] | 0;
    AEAD_K[1] = BLK_U32[1] - SIGMA32[1] | 0;
    AEAD_K[2] = BLK_U32[2] - SIGMA32[2] | 0;
    AEAD_K[3] = BLK_U32[3] - SIGMA32[3] | 0;
    AEAD_K[4] = BLK_U32[12] - AEAD_I[0] | 0;
    AEAD_K[5] = BLK_U32[13] - AEAD_I[1] | 0;
    AEAD_K[6] = BLK_U32[14] - AEAD_I[2] | 0;
    AEAD_K[7] = BLK_U32[15] - AEAD_I[3] | 0;
    AEAD_N[0] = 0;
    AEAD_N[1] = i32le(nonce, 16);
    AEAD_N[2] = i32le(nonce, 20);
  } else {
    if (nonce.length !== 12)
      throw new Error("arx: nonce must be 12 or 16 bytes");
    AEAD_N[0] = i32le(nonce, 0);
    AEAD_N[1] = i32le(nonce, 4);
    AEAD_N[2] = i32le(nonce, 8);
  }
}
function xorAeadPayload(src, dst) {
  const len = src.length;
  const fullBytes = len - len % 64;
  let cnt = 1;
  if (fullBytes > 0) {
    if (isLE2 && ((src.byteOffset | dst.byteOffset) & 3) === 0) {
      const d32 = u322(src);
      const o32 = u322(dst);
      const fullWords = fullBytes / 4;
      for (let p = 0; p < fullWords; p += 16, cnt++) {
        chachaCore(SIGMA32, AEAD_K, AEAD_N, BLK_U32, cnt);
        for (let j = 0; j < 16; j++)
          o32[p + j] = d32[p + j] ^ BLK_U32[j];
      }
    } else {
      for (let pos = 0; pos < fullBytes; pos += 64, cnt++) {
        chachaCore(SIGMA32, AEAD_K, AEAD_N, BLK_U32, cnt);
        if (!isLE2)
          swap32IfBE2(BLK_U32);
        for (let j = 0; j < 64; j++)
          dst[pos + j] = src[pos + j] ^ BLK_U8[j];
      }
    }
  }
  const rem = len - fullBytes;
  if (rem > 0) {
    chachaCore(SIGMA32, AEAD_K, AEAD_N, BLK_U32, cnt);
    if (!isLE2)
      swap32IfBE2(BLK_U32);
    for (let j = 0; j < rem; j++)
      dst[fullBytes + j] = src[fullBytes + j] ^ BLK_U8[j];
  }
}
function absorbPadded(buf) {
  const len = buf.length;
  let pos = 0;
  if (len >= 128 && isLE2) {
    const full32 = len - len % 32;
    if ((buf.byteOffset & 3) === 0) {
      _polyBlocks2Way(POLY_ST, new Int32Array(buf.buffer, buf.byteOffset, full32 / 4), full32 / 4);
      pos = full32;
    } else {
      for (; pos < full32; ) {
        const take = Math.min(4096, full32 - pos);
        CHUNK_U8.set(buf.subarray(pos, pos + take));
        _polyBlocks2Way(POLY_ST, CHUNK_I32, take >>> 2);
        pos += take;
      }
      CHUNK_I32.fill(0);
    }
  }
  const full16 = len - len % 16;
  for (; pos < full16; pos += 16) {
    _polyStep1(POLY_ST, i32le(buf, pos), i32le(buf, pos + 4), i32le(buf, pos + 8), i32le(buf, pos + 12));
  }
  const rem = len - full16;
  if (rem > 0) {
    BLK_U32.fill(0, 0, 4);
    for (let j = 0; j < rem; j++)
      BLK_U8[j] = buf[full16 + j];
    _polyStep1(POLY_ST, i32le(BLK_U8, 0), i32le(BLK_U8, 4), i32le(BLK_U8, 8), i32le(BLK_U8, 12));
  }
}
function computeTag(ct, aad, tagOut, off, authKey) {
  const aadLen = aad ? aad.length : 0;
  const wantR2 = isLE2 && (ct.length >= 128 || aadLen >= 128);
  if (authKey) {
    for (let i = 0; i < 4; i++)
      POLY_PAD[i] = i32le(authKey, 16 + i * 4) >>> 0;
    _polyInitKey(POLY_ST, i32le(authKey, 0), i32le(authKey, 4), i32le(authKey, 8), i32le(authKey, 12), wantR2);
  } else {
    chachaCore(SIGMA32, AEAD_K, AEAD_N, BLK_U32, 0);
    POLY_PAD[0] = BLK_U32[4];
    POLY_PAD[1] = BLK_U32[5];
    POLY_PAD[2] = BLK_U32[6];
    POLY_PAD[3] = BLK_U32[7];
    _polyInitKey(POLY_ST, BLK_U32[0] | 0, BLK_U32[1] | 0, BLK_U32[2] | 0, BLK_U32[3] | 0, wantR2);
  }
  if (aadLen > 0)
    absorbPadded(aad);
  if (ct.length > 0)
    absorbPadded(ct);
  _polyStep1(POLY_ST, aadLen | 0, Math.floor(aadLen / 4294967296) | 0, ct.length | 0, Math.floor(ct.length / 4294967296) | 0);
  _polyFinalize(POLY_ST, POLY_PAD, tagOut, off);
}
function wipeAead(clearTag) {
  AEAD_K.fill(0);
  AEAD_N.fill(0);
  AEAD_I.fill(0);
  BLK_U32.fill(0);
  POLY_ST.fill(0);
  POLY_PAD.fill(0);
  if (clearTag)
    TAG_BUF.fill(0);
}
function pinAAD(AAD) {
  return AAD === void 0 ? void 0 : abytes3(AAD, void 0, "AAD").subarray(0, AAD.length);
}
function makeAead(isX) {
  return (key, nonce, AAD, ...extra) => {
    _checkExtraAAD(extra, true);
    return {
      encrypt(plaintext, output) {
        const aad = pinAAD(AAD);
        const plength = plaintext.length;
        checkAeadLength(plength);
        const out = _getPoly1305Output(plength + 16, output, key, nonce, aad);
        const oPlain = out.subarray(0, plength);
        try {
          loadAeadKeyNonce(key, nonce, isX);
          let src = plaintext;
          if (output && overlapBytes(plaintext, oPlain) && plaintext.byteOffset < oPlain.byteOffset) {
            oPlain.set(plaintext);
            src = oPlain;
          }
          xorAeadPayload(src, oPlain);
          computeTag(oPlain, aad, out, plength);
          return out;
        } finally {
          wipeAead(false);
        }
      },
      decrypt(ciphertext, output) {
        const aad = pinAAD(AAD);
        const plength = ciphertext.length - 16;
        checkAeadLength(plength);
        const out = _getPoly1305Output(plength, output, key, nonce);
        const data = ciphertext.subarray(0, plength);
        const passedTag = ciphertext.subarray(plength);
        try {
          loadAeadKeyNonce(key, nonce, isX);
          computeTag(data, aad, TAG_BUF, 0);
          if (!equalBytes2(passedTag, TAG_BUF))
            throw new Error("invalid tag");
          let src = data;
          if (output && overlapBytes(data, out) && data.byteOffset < out.byteOffset) {
            out.set(data);
            src = out;
          }
          xorAeadPayload(src, out);
          return out;
        } finally {
          wipeAead(true);
        }
      }
    };
  };
}
var chacha20orig, chacha20, xchacha20, chacha8, chacha12, __TESTS, SIGMA32, AEAD_K, AEAD_N, AEAD_I, AEAD_I1, BLK_U8, BLK_U32, CHUNK_U8, CHUNK_I32, POLY_ST, POLY_PAD, TAG_BUF, ZEROS32, MAX_AEAD_LENGTH, _poly1305_aead, chacha20poly1305, xchacha20poly1305, rngChacha20, rngChacha8;
var init_chacha = __esm({
  "../dl/node_modules/@noble/ciphers/chacha.js"() {
    init_arx();
    init_poly1305();
    init_utils3();
    chacha20orig = /* @__PURE__ */ _createCipher(chachaCore, true, void 0, 8);
    chacha20 = /* @__PURE__ */ _createCipher(chachaCore, false, void 0, 4);
    xchacha20 = /* @__PURE__ */ _createCipher(chachaCore, false, hchacha, 8);
    chacha8 = /* @__PURE__ */ _createCipher(chachaCore, false, void 0, 4, false, 8);
    chacha12 = /* @__PURE__ */ _createCipher(chachaCore, false, void 0, 4, false, 12);
    __TESTS = /* @__PURE__ */ Object.freeze({ chachaCore });
    SIGMA32 = /* @__PURE__ */ Uint32Array.of(1634760805, 857760878, 2036477234, 1797285236);
    AEAD_K = /* @__PURE__ */ new Uint32Array(8);
    AEAD_N = /* @__PURE__ */ new Uint32Array(3);
    AEAD_I = /* @__PURE__ */ new Uint32Array(4);
    AEAD_I1 = /* @__PURE__ */ (() => AEAD_I.subarray(1))();
    BLK_U8 = /* @__PURE__ */ new Uint8Array(64);
    BLK_U32 = /* @__PURE__ */ (() => new Uint32Array(BLK_U8.buffer))();
    CHUNK_U8 = /* @__PURE__ */ new Uint8Array(4096);
    CHUNK_I32 = /* @__PURE__ */ (() => new Int32Array(CHUNK_U8.buffer))();
    POLY_ST = /* @__PURE__ */ new Float64Array(18);
    POLY_PAD = /* @__PURE__ */ new Uint32Array(4);
    TAG_BUF = /* @__PURE__ */ new Uint8Array(16);
    ZEROS32 = /* @__PURE__ */ new Uint8Array(32);
    MAX_AEAD_LENGTH = 4294967294 * 64;
    _poly1305_aead = (xorStream) => (key, nonce, AAD, ...extra) => {
      _checkExtraAAD(extra, true);
      return {
        encrypt(plaintext, output) {
          const aad = pinAAD(AAD);
          const plength = plaintext.length;
          const out = _getPoly1305Output(plength + 16, output, key, nonce, aad);
          const oPlain = out.subarray(0, plength);
          const authKey = xorStream(key, nonce, ZEROS32);
          try {
            oPlain.set(plaintext);
            xorStream(key, nonce, oPlain, oPlain, 1);
            computeTag(oPlain, aad, out, plength, authKey);
            return out;
          } finally {
            clean2(authKey);
            wipeAead(false);
          }
        },
        decrypt(ciphertext, output) {
          const aad = pinAAD(AAD);
          const plength = ciphertext.length - 16;
          const out = _getPoly1305Output(plength, output, key, nonce);
          const data = ciphertext.subarray(0, plength);
          const passedTag = ciphertext.subarray(plength);
          const authKey = xorStream(key, nonce, ZEROS32);
          try {
            computeTag(data, aad, TAG_BUF, 0, authKey);
            if (!equalBytes2(passedTag, TAG_BUF))
              throw new Error("invalid tag");
            out.set(data);
            xorStream(key, nonce, out, out, 1);
            return out;
          } finally {
            clean2(authKey);
            wipeAead(true);
          }
        }
      };
    };
    chacha20poly1305 = /* @__PURE__ */ wrapCipher(
      { blockSize: 64, nonceLength: 12, tagLength: 16, withAAD: true },
      /* @__PURE__ */ makeAead(false)
    );
    xchacha20poly1305 = /* @__PURE__ */ wrapCipher(
      { blockSize: 64, nonceLength: 24, tagLength: 16, withAAD: true },
      /* @__PURE__ */ makeAead(true)
    );
    rngChacha20 = /* @__PURE__ */ createPRG(chacha20orig, 64, 32, 8);
    rngChacha8 = /* @__PURE__ */ createPRG(chacha8, 64, 32, 12);
  }
});

// ../dl/node_modules/@noble/hashes/_blake.js
function G1s(a, b, c, d, x) {
  a = a + b + x | 0;
  d = rotr(d ^ a, 16);
  c = c + d | 0;
  b = rotr(b ^ c, 12);
  return { a, b, c, d };
}
function G2s(a, b, c, d, x) {
  a = a + b + x | 0;
  d = rotr(d ^ a, 8);
  c = c + d | 0;
  b = rotr(b ^ c, 7);
  return { a, b, c, d };
}
var BSIGMA;
var init_blake = __esm({
  "../dl/node_modules/@noble/hashes/_blake.js"() {
    init_utils();
    BSIGMA = /* @__PURE__ */ (() => {
      const hex = "0123456789abcdefea489fd61c02b753b8c052fdae3671947931dcbe265a40f8905724afe1bc683d2c6a0b834d75fe19c51fed4a0763928bdb7ec13950f4862a6fe9b308c2d714a5a2847615fb9e3cd0";
      const t = new Uint8Array(256);
      for (let i = 0; i < 256; i++)
        t[i] = parseInt(hex[i % 160], 16);
      return t;
    })();
  }
});

// ../dl/node_modules/@noble/hashes/blake2.js
var blake2_exports = {};
__export(blake2_exports, {
  _BLAKE2: () => _BLAKE2,
  _BLAKE2b: () => _BLAKE2b,
  _BLAKE2s: () => _BLAKE2s,
  _compress: () => _compress,
  blake2b: () => blake2b,
  blake2s: () => blake2s
});
function checkBlake2Opts(outputLen, opts = {}, keyLen, saltLen, persLen) {
  anumber(keyLen);
  if (outputLen <= 0 || outputLen > keyLen)
    throw new Error('"dkLen" must be 1..' + keyLen + ", got " + outputLen);
  const { key, salt, personalization } = opts;
  if (key !== void 0) {
    abytes(key, void 0, "key");
    if (key.length < 1 || key.length > keyLen)
      throw new Error('"key" expected to be undefined or of length=1..' + keyLen);
  }
  if (salt !== void 0)
    abytes(salt, saltLen, "salt");
  if (personalization !== void 0)
    abytes(personalization, persLen, "personalization");
}
function _compress(s, offset, msg, rounds, v0, v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13, v14, v15) {
  let j = 0;
  for (let i = 0; i < rounds; i++) {
    ({ a: v0, b: v4, c: v8, d: v12 } = G1s(v0, v4, v8, v12, msg[offset + s[j++]]));
    ({ a: v0, b: v4, c: v8, d: v12 } = G2s(v0, v4, v8, v12, msg[offset + s[j++]]));
    ({ a: v1, b: v5, c: v9, d: v13 } = G1s(v1, v5, v9, v13, msg[offset + s[j++]]));
    ({ a: v1, b: v5, c: v9, d: v13 } = G2s(v1, v5, v9, v13, msg[offset + s[j++]]));
    ({ a: v2, b: v6, c: v10, d: v14 } = G1s(v2, v6, v10, v14, msg[offset + s[j++]]));
    ({ a: v2, b: v6, c: v10, d: v14 } = G2s(v2, v6, v10, v14, msg[offset + s[j++]]));
    ({ a: v3, b: v7, c: v11, d: v15 } = G1s(v3, v7, v11, v15, msg[offset + s[j++]]));
    ({ a: v3, b: v7, c: v11, d: v15 } = G2s(v3, v7, v11, v15, msg[offset + s[j++]]));
    ({ a: v0, b: v5, c: v10, d: v15 } = G1s(v0, v5, v10, v15, msg[offset + s[j++]]));
    ({ a: v0, b: v5, c: v10, d: v15 } = G2s(v0, v5, v10, v15, msg[offset + s[j++]]));
    ({ a: v1, b: v6, c: v11, d: v12 } = G1s(v1, v6, v11, v12, msg[offset + s[j++]]));
    ({ a: v1, b: v6, c: v11, d: v12 } = G2s(v1, v6, v11, v12, msg[offset + s[j++]]));
    ({ a: v2, b: v7, c: v8, d: v13 } = G1s(v2, v7, v8, v13, msg[offset + s[j++]]));
    ({ a: v2, b: v7, c: v8, d: v13 } = G2s(v2, v7, v8, v13, msg[offset + s[j++]]));
    ({ a: v3, b: v4, c: v9, d: v14 } = G1s(v3, v4, v9, v14, msg[offset + s[j++]]));
    ({ a: v3, b: v4, c: v9, d: v14 } = G2s(v3, v4, v9, v14, msg[offset + s[j++]]));
  }
  return { v0, v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13, v14, v15 };
}
function blake2sWrap(stateful) {
  const sharedState = { length: 0, S: new Int32Array(8) };
  const sharedMsg = new Int32Array(new ArrayBuffer(64));
  let busy = false;
  const compress = Function.prototype.call.bind(_BLAKE2s.prototype.compress);
  function core(input, len, msg, state) {
    let pos = 0;
    for (; pos + 4 <= len; pos += 4)
      msg[pos >>> 2] = input[pos] | input[pos + 1] << 8 | input[pos + 2] << 16 | input[pos + 3] << 24;
    let word = 0;
    for (let shift = 0; pos < len; pos++, shift += 8)
      word |= input[pos] << shift;
    if (pos & 3)
      msg[pos >>> 2] = word;
    const S = state.S;
    state.length = len;
    S.set(B2S_IV);
    S[0] ^= 16842784;
    compress(state, msg, 0, true);
    const out = new Uint8Array(32);
    for (let i = 0; i < 8; i++) {
      const v = S[i];
      const off = i << 2;
      out[off] = v;
      out[off + 1] = v >>> 8;
      out[off + 2] = v >>> 16;
      out[off + 3] = v >>> 24;
    }
    return out;
  }
  const hashOneShot = (input, len) => {
    const shared = !busy;
    const state = shared ? sharedState : { length: 0, S: new Int32Array(8) };
    const words = shared ? sharedMsg : new Int32Array(16);
    if (shared)
      busy = true;
    try {
      return core(input, len, words, state);
    } finally {
      for (let i = 0; i < 16; i++)
        words[i] = 0;
      for (let i = 0; i < 8; i++)
        state.S[i] = 0;
      state.length = 0;
      if (shared)
        busy = false;
    }
  };
  return _wrapShortHash(stateful, 64, hashOneShot, true);
}
var B2_KEYS, B2B_IV, BSIGMA2, swapWordsIfBE, _BLAKE2, _BLAKE2b, blake2b, B2S_IV, _BLAKE2s, blake2s;
var init_blake2 = __esm({
  "../dl/node_modules/@noble/hashes/blake2.js"() {
    init_blake();
    init_md();
    init_utils();
    B2_KEYS = ["dkLen", "key", "salt", "personalization"];
    B2B_IV = /* @__PURE__ */ Int32Array.from([
      4089235720,
      1779033703,
      2227873595,
      3144134277,
      4271175723,
      1013904242,
      1595750129,
      2773480762,
      2917565137,
      1359893119,
      725511199,
      2600822924,
      4215389547,
      528734635,
      327033209,
      1541459225
    ]);
    BSIGMA2 = /* @__PURE__ */ (() => {
      const t = new Uint8Array(192);
      for (let i = 0; i < 192; i++)
        t[i] = BSIGMA[i] << 1;
      return t;
    })();
    swapWordsIfBE = swap32IfBE;
    _BLAKE2 = class {
      constructor(blockLen, outputLen, words) {
        __publicField(this, "S");
        __publicField(this, "buffer");
        __publicField(this, "buffer32");
        __publicField(this, "words");
        __publicField(this, "finished", false);
        __publicField(this, "destroyed", false);
        __publicField(this, "length", 0);
        __publicField(this, "pos", 0);
        __publicField(this, "blockLen");
        __publicField(this, "outputLen");
        __publicField(this, "canXOF", false);
        anumber(blockLen);
        anumber(outputLen);
        this.blockLen = blockLen;
        this.outputLen = outputLen;
        this.buffer = new Uint8Array(blockLen);
        this.words = words || Uint32Array;
        this.buffer32 = new this.words(this.buffer.buffer, 0, blockLen >>> 2);
      }
      update(data) {
        aexists(this);
        abytes(data);
        const { blockLen, buffer, buffer32 } = this;
        const len = data.length;
        const offset = data.byteOffset;
        const buf = data.buffer;
        for (let pos = 0; pos < len; ) {
          if (this.pos === blockLen) {
            swapWordsIfBE(buffer32);
            this.compress(buffer32, 0, false);
            swapWordsIfBE(buffer32);
            this.pos = 0;
          }
          const take = Math.min(blockLen - this.pos, len - pos);
          const dataOffset = offset + pos;
          if (isLE && take === blockLen && !(dataOffset % 4) && pos + take < len) {
            const data32 = new this.words(buf, dataOffset, Math.floor((len - pos) / 4));
            for (let pos32 = 0; pos + blockLen < len; pos32 += buffer32.length, pos += blockLen) {
              this.length += blockLen;
              this.compress(data32, pos32, false);
            }
            continue;
          }
          buffer.set(pos === 0 && take === len ? data : data.subarray(pos, pos + take), this.pos);
          this.pos += take;
          this.length += take;
          pos += take;
        }
        return this;
      }
      digestInto(out) {
        aexists(this);
        aoutput(out, this);
        if (out.byteOffset & 3)
          throw new RangeError('"output" expected 4-byte aligned byteOffset, got ' + out.byteOffset);
        const { pos, buffer32 } = this;
        this.finished = true;
        this.buffer.fill(0, pos);
        swapWordsIfBE(buffer32);
        this.compress(buffer32, 0, true);
        swapWordsIfBE(buffer32);
        const state = this.get();
        const out32 = out === this.buffer ? buffer32 : u32(out);
        const full = Math.floor(this.outputLen / 4);
        for (let i = 0; i < full; i++)
          out32[i] = swap8IfBE(state[i]);
        const tail = this.outputLen % 4;
        if (!tail)
          return;
        const off = full * 4;
        const word = state[full];
        for (let i = 0; i < tail; i++)
          out[off + i] = word >>> 8 * i;
      }
      digest() {
        const { buffer, outputLen } = this;
        this.digestInto(buffer);
        const res = buffer.slice(0, outputLen);
        this.destroy();
        return res;
      }
      _cloneInto(to) {
        const { buffer, length, finished, destroyed, outputLen, pos } = this;
        to ||= new this.constructor({ dkLen: outputLen });
        if (this.S)
          to.S.set(this.S);
        to.buffer.set(buffer);
        to.destroyed = destroyed;
        to.finished = finished;
        to.length = length;
        to.pos = pos;
        to.outputLen = outputLen;
        return to;
      }
      clone() {
        return this._cloneInto();
      }
    };
    _BLAKE2b = class extends _BLAKE2 {
      constructor(opts = {}) {
        opts = checkOpts({}, opts, "opts", B2_KEYS);
        const olen = opts.dkLen === void 0 ? 64 : opts.dkLen;
        super(128, olen, Int32Array);
        // Same IV words as SHA-512 / BLAKE2b, encoded as LE u32 low/high halves.
        __publicField(this, "S", B2B_IV.slice());
        checkBlake2Opts(olen, opts, 64, 16, 16);
        let { key, personalization, salt } = opts;
        let keyLength = 0;
        if (key !== void 0) {
          abytes(key, void 0, "key");
          keyLength = key.length;
        }
        const H = this.S;
        H[0] ^= this.outputLen | keyLength << 8 | 1 << 16 | 1 << 24;
        if (salt !== void 0) {
          const slt = u32(copyBytes(salt));
          for (let i = 0; i < 4; i++)
            H[8 + i] ^= swap8IfBE(slt[i]);
        }
        if (personalization !== void 0) {
          const pers = u32(copyBytes(personalization));
          for (let i = 0; i < 4; i++)
            H[12 + i] ^= swap8IfBE(pers[i]);
        }
        if (key !== void 0) {
          const tmp = new Uint8Array(this.blockLen);
          tmp.set(key);
          this.update(tmp);
          clean(tmp);
        }
      }
      get() {
        return this.S;
      }
      // BEGIN generated BLAKE2b compression
      // Generated by test/misc/unrolled-blake2.js from RFC 7693 SIGMA. Do not edit by hand.
      // Work vector in 32 scalar locals, one round body looped twelve times with pure int32
      // unsigned-compare carries and pre-doubled BSIGMA2 (avoids float64 carries and divisions).
      // prettier-ignore
      compress(msg, offset, isLast) {
        const length = this.length, H = this.S;
        let v0l = H[0], v0h = H[1];
        let v1l = H[2], v1h = H[3];
        let v2l = H[4], v2h = H[5];
        let v3l = H[6], v3h = H[7];
        let v4l = H[8], v4h = H[9];
        let v5l = H[10], v5h = H[11];
        let v6l = H[12], v6h = H[13];
        let v7l = H[14], v7h = H[15];
        let v8l = B2B_IV[0], v8h = B2B_IV[1];
        let v9l = B2B_IV[2], v9h = B2B_IV[3];
        let v10l = B2B_IV[4], v10h = B2B_IV[5];
        let v11l = B2B_IV[6], v11h = B2B_IV[7];
        let v12l = B2B_IV[8] ^ (length | 0), v12h = B2B_IV[9] ^ (length / 4294967296 | 0);
        let v13l = B2B_IV[10], v13h = B2B_IV[11];
        let v14l = isLast ? ~B2B_IV[12] : B2B_IV[12], v14h = isLast ? ~B2B_IV[13] : B2B_IV[13];
        let v15l = B2B_IV[14], v15h = B2B_IV[15];
        let xh = 0, xl = 0, m = 0;
        const S = BSIGMA2;
        for (let j = 0; j < 192; j += 16) {
          m = S[j];
          xl = v0l + v4l | 0;
          xh = +(xl >>> 0 < v0l >>> 0);
          v0l = xl + msg[offset + m] | 0;
          xh = xh + +(v0l >>> 0 < xl >>> 0) | 0;
          v0h = ((v0h + v4h | 0) + msg[offset + m + 1] | 0) + xh | 0;
          xh = v12h ^ v0h;
          xl = v12l ^ v0l;
          v12h = xl;
          v12l = xh;
          xl = v8l + v12l | 0;
          v8h = (v8h + v12h | 0) + +(xl >>> 0 < v8l >>> 0) | 0;
          v8l = xl;
          xh = v4h ^ v8h;
          xl = v4l ^ v8l;
          v4h = xh >>> 24 | xl << 8;
          v4l = xh << 8 | xl >>> 24;
          m = S[j + 1];
          xl = v0l + v4l | 0;
          xh = +(xl >>> 0 < v0l >>> 0);
          v0l = xl + msg[offset + m] | 0;
          xh = xh + +(v0l >>> 0 < xl >>> 0) | 0;
          v0h = ((v0h + v4h | 0) + msg[offset + m + 1] | 0) + xh | 0;
          xh = v12h ^ v0h;
          xl = v12l ^ v0l;
          v12h = xh >>> 16 | xl << 16;
          v12l = xh << 16 | xl >>> 16;
          xl = v8l + v12l | 0;
          v8h = (v8h + v12h | 0) + +(xl >>> 0 < v8l >>> 0) | 0;
          v8l = xl;
          xh = v4h ^ v8h;
          xl = v4l ^ v8l;
          v4h = xh << 1 | xl >>> 31;
          v4l = xh >>> 31 | xl << 1;
          m = S[j + 2];
          xl = v1l + v5l | 0;
          xh = +(xl >>> 0 < v1l >>> 0);
          v1l = xl + msg[offset + m] | 0;
          xh = xh + +(v1l >>> 0 < xl >>> 0) | 0;
          v1h = ((v1h + v5h | 0) + msg[offset + m + 1] | 0) + xh | 0;
          xh = v13h ^ v1h;
          xl = v13l ^ v1l;
          v13h = xl;
          v13l = xh;
          xl = v9l + v13l | 0;
          v9h = (v9h + v13h | 0) + +(xl >>> 0 < v9l >>> 0) | 0;
          v9l = xl;
          xh = v5h ^ v9h;
          xl = v5l ^ v9l;
          v5h = xh >>> 24 | xl << 8;
          v5l = xh << 8 | xl >>> 24;
          m = S[j + 3];
          xl = v1l + v5l | 0;
          xh = +(xl >>> 0 < v1l >>> 0);
          v1l = xl + msg[offset + m] | 0;
          xh = xh + +(v1l >>> 0 < xl >>> 0) | 0;
          v1h = ((v1h + v5h | 0) + msg[offset + m + 1] | 0) + xh | 0;
          xh = v13h ^ v1h;
          xl = v13l ^ v1l;
          v13h = xh >>> 16 | xl << 16;
          v13l = xh << 16 | xl >>> 16;
          xl = v9l + v13l | 0;
          v9h = (v9h + v13h | 0) + +(xl >>> 0 < v9l >>> 0) | 0;
          v9l = xl;
          xh = v5h ^ v9h;
          xl = v5l ^ v9l;
          v5h = xh << 1 | xl >>> 31;
          v5l = xh >>> 31 | xl << 1;
          m = S[j + 4];
          xl = v2l + v6l | 0;
          xh = +(xl >>> 0 < v2l >>> 0);
          v2l = xl + msg[offset + m] | 0;
          xh = xh + +(v2l >>> 0 < xl >>> 0) | 0;
          v2h = ((v2h + v6h | 0) + msg[offset + m + 1] | 0) + xh | 0;
          xh = v14h ^ v2h;
          xl = v14l ^ v2l;
          v14h = xl;
          v14l = xh;
          xl = v10l + v14l | 0;
          v10h = (v10h + v14h | 0) + +(xl >>> 0 < v10l >>> 0) | 0;
          v10l = xl;
          xh = v6h ^ v10h;
          xl = v6l ^ v10l;
          v6h = xh >>> 24 | xl << 8;
          v6l = xh << 8 | xl >>> 24;
          m = S[j + 5];
          xl = v2l + v6l | 0;
          xh = +(xl >>> 0 < v2l >>> 0);
          v2l = xl + msg[offset + m] | 0;
          xh = xh + +(v2l >>> 0 < xl >>> 0) | 0;
          v2h = ((v2h + v6h | 0) + msg[offset + m + 1] | 0) + xh | 0;
          xh = v14h ^ v2h;
          xl = v14l ^ v2l;
          v14h = xh >>> 16 | xl << 16;
          v14l = xh << 16 | xl >>> 16;
          xl = v10l + v14l | 0;
          v10h = (v10h + v14h | 0) + +(xl >>> 0 < v10l >>> 0) | 0;
          v10l = xl;
          xh = v6h ^ v10h;
          xl = v6l ^ v10l;
          v6h = xh << 1 | xl >>> 31;
          v6l = xh >>> 31 | xl << 1;
          m = S[j + 6];
          xl = v3l + v7l | 0;
          xh = +(xl >>> 0 < v3l >>> 0);
          v3l = xl + msg[offset + m] | 0;
          xh = xh + +(v3l >>> 0 < xl >>> 0) | 0;
          v3h = ((v3h + v7h | 0) + msg[offset + m + 1] | 0) + xh | 0;
          xh = v15h ^ v3h;
          xl = v15l ^ v3l;
          v15h = xl;
          v15l = xh;
          xl = v11l + v15l | 0;
          v11h = (v11h + v15h | 0) + +(xl >>> 0 < v11l >>> 0) | 0;
          v11l = xl;
          xh = v7h ^ v11h;
          xl = v7l ^ v11l;
          v7h = xh >>> 24 | xl << 8;
          v7l = xh << 8 | xl >>> 24;
          m = S[j + 7];
          xl = v3l + v7l | 0;
          xh = +(xl >>> 0 < v3l >>> 0);
          v3l = xl + msg[offset + m] | 0;
          xh = xh + +(v3l >>> 0 < xl >>> 0) | 0;
          v3h = ((v3h + v7h | 0) + msg[offset + m + 1] | 0) + xh | 0;
          xh = v15h ^ v3h;
          xl = v15l ^ v3l;
          v15h = xh >>> 16 | xl << 16;
          v15l = xh << 16 | xl >>> 16;
          xl = v11l + v15l | 0;
          v11h = (v11h + v15h | 0) + +(xl >>> 0 < v11l >>> 0) | 0;
          v11l = xl;
          xh = v7h ^ v11h;
          xl = v7l ^ v11l;
          v7h = xh << 1 | xl >>> 31;
          v7l = xh >>> 31 | xl << 1;
          m = S[j + 8];
          xl = v0l + v5l | 0;
          xh = +(xl >>> 0 < v0l >>> 0);
          v0l = xl + msg[offset + m] | 0;
          xh = xh + +(v0l >>> 0 < xl >>> 0) | 0;
          v0h = ((v0h + v5h | 0) + msg[offset + m + 1] | 0) + xh | 0;
          xh = v15h ^ v0h;
          xl = v15l ^ v0l;
          v15h = xl;
          v15l = xh;
          xl = v10l + v15l | 0;
          v10h = (v10h + v15h | 0) + +(xl >>> 0 < v10l >>> 0) | 0;
          v10l = xl;
          xh = v5h ^ v10h;
          xl = v5l ^ v10l;
          v5h = xh >>> 24 | xl << 8;
          v5l = xh << 8 | xl >>> 24;
          m = S[j + 9];
          xl = v0l + v5l | 0;
          xh = +(xl >>> 0 < v0l >>> 0);
          v0l = xl + msg[offset + m] | 0;
          xh = xh + +(v0l >>> 0 < xl >>> 0) | 0;
          v0h = ((v0h + v5h | 0) + msg[offset + m + 1] | 0) + xh | 0;
          xh = v15h ^ v0h;
          xl = v15l ^ v0l;
          v15h = xh >>> 16 | xl << 16;
          v15l = xh << 16 | xl >>> 16;
          xl = v10l + v15l | 0;
          v10h = (v10h + v15h | 0) + +(xl >>> 0 < v10l >>> 0) | 0;
          v10l = xl;
          xh = v5h ^ v10h;
          xl = v5l ^ v10l;
          v5h = xh << 1 | xl >>> 31;
          v5l = xh >>> 31 | xl << 1;
          m = S[j + 10];
          xl = v1l + v6l | 0;
          xh = +(xl >>> 0 < v1l >>> 0);
          v1l = xl + msg[offset + m] | 0;
          xh = xh + +(v1l >>> 0 < xl >>> 0) | 0;
          v1h = ((v1h + v6h | 0) + msg[offset + m + 1] | 0) + xh | 0;
          xh = v12h ^ v1h;
          xl = v12l ^ v1l;
          v12h = xl;
          v12l = xh;
          xl = v11l + v12l | 0;
          v11h = (v11h + v12h | 0) + +(xl >>> 0 < v11l >>> 0) | 0;
          v11l = xl;
          xh = v6h ^ v11h;
          xl = v6l ^ v11l;
          v6h = xh >>> 24 | xl << 8;
          v6l = xh << 8 | xl >>> 24;
          m = S[j + 11];
          xl = v1l + v6l | 0;
          xh = +(xl >>> 0 < v1l >>> 0);
          v1l = xl + msg[offset + m] | 0;
          xh = xh + +(v1l >>> 0 < xl >>> 0) | 0;
          v1h = ((v1h + v6h | 0) + msg[offset + m + 1] | 0) + xh | 0;
          xh = v12h ^ v1h;
          xl = v12l ^ v1l;
          v12h = xh >>> 16 | xl << 16;
          v12l = xh << 16 | xl >>> 16;
          xl = v11l + v12l | 0;
          v11h = (v11h + v12h | 0) + +(xl >>> 0 < v11l >>> 0) | 0;
          v11l = xl;
          xh = v6h ^ v11h;
          xl = v6l ^ v11l;
          v6h = xh << 1 | xl >>> 31;
          v6l = xh >>> 31 | xl << 1;
          m = S[j + 12];
          xl = v2l + v7l | 0;
          xh = +(xl >>> 0 < v2l >>> 0);
          v2l = xl + msg[offset + m] | 0;
          xh = xh + +(v2l >>> 0 < xl >>> 0) | 0;
          v2h = ((v2h + v7h | 0) + msg[offset + m + 1] | 0) + xh | 0;
          xh = v13h ^ v2h;
          xl = v13l ^ v2l;
          v13h = xl;
          v13l = xh;
          xl = v8l + v13l | 0;
          v8h = (v8h + v13h | 0) + +(xl >>> 0 < v8l >>> 0) | 0;
          v8l = xl;
          xh = v7h ^ v8h;
          xl = v7l ^ v8l;
          v7h = xh >>> 24 | xl << 8;
          v7l = xh << 8 | xl >>> 24;
          m = S[j + 13];
          xl = v2l + v7l | 0;
          xh = +(xl >>> 0 < v2l >>> 0);
          v2l = xl + msg[offset + m] | 0;
          xh = xh + +(v2l >>> 0 < xl >>> 0) | 0;
          v2h = ((v2h + v7h | 0) + msg[offset + m + 1] | 0) + xh | 0;
          xh = v13h ^ v2h;
          xl = v13l ^ v2l;
          v13h = xh >>> 16 | xl << 16;
          v13l = xh << 16 | xl >>> 16;
          xl = v8l + v13l | 0;
          v8h = (v8h + v13h | 0) + +(xl >>> 0 < v8l >>> 0) | 0;
          v8l = xl;
          xh = v7h ^ v8h;
          xl = v7l ^ v8l;
          v7h = xh << 1 | xl >>> 31;
          v7l = xh >>> 31 | xl << 1;
          m = S[j + 14];
          xl = v3l + v4l | 0;
          xh = +(xl >>> 0 < v3l >>> 0);
          v3l = xl + msg[offset + m] | 0;
          xh = xh + +(v3l >>> 0 < xl >>> 0) | 0;
          v3h = ((v3h + v4h | 0) + msg[offset + m + 1] | 0) + xh | 0;
          xh = v14h ^ v3h;
          xl = v14l ^ v3l;
          v14h = xl;
          v14l = xh;
          xl = v9l + v14l | 0;
          v9h = (v9h + v14h | 0) + +(xl >>> 0 < v9l >>> 0) | 0;
          v9l = xl;
          xh = v4h ^ v9h;
          xl = v4l ^ v9l;
          v4h = xh >>> 24 | xl << 8;
          v4l = xh << 8 | xl >>> 24;
          m = S[j + 15];
          xl = v3l + v4l | 0;
          xh = +(xl >>> 0 < v3l >>> 0);
          v3l = xl + msg[offset + m] | 0;
          xh = xh + +(v3l >>> 0 < xl >>> 0) | 0;
          v3h = ((v3h + v4h | 0) + msg[offset + m + 1] | 0) + xh | 0;
          xh = v14h ^ v3h;
          xl = v14l ^ v3l;
          v14h = xh >>> 16 | xl << 16;
          v14l = xh << 16 | xl >>> 16;
          xl = v9l + v14l | 0;
          v9h = (v9h + v14h | 0) + +(xl >>> 0 < v9l >>> 0) | 0;
          v9l = xl;
          xh = v4h ^ v9h;
          xl = v4l ^ v9l;
          v4h = xh << 1 | xl >>> 31;
          v4l = xh >>> 31 | xl << 1;
        }
        H[0] ^= v0l ^ v8l;
        H[1] ^= v0h ^ v8h;
        H[2] ^= v1l ^ v9l;
        H[3] ^= v1h ^ v9h;
        H[4] ^= v2l ^ v10l;
        H[5] ^= v2h ^ v10h;
        H[6] ^= v3l ^ v11l;
        H[7] ^= v3h ^ v11h;
        H[8] ^= v4l ^ v12l;
        H[9] ^= v4h ^ v12h;
        H[10] ^= v5l ^ v13l;
        H[11] ^= v5h ^ v13h;
        H[12] ^= v6l ^ v14l;
        H[13] ^= v6h ^ v14h;
        H[14] ^= v7l ^ v15l;
        H[15] ^= v7h ^ v15h;
      }
      // END generated BLAKE2b compression
      destroy() {
        this.destroyed = true;
        clean(this.buffer32, this.S);
      }
    };
    blake2b = /* @__PURE__ */ _createHasher((opts) => new _BLAKE2b(opts));
    B2S_IV = /* @__PURE__ */ Int32Array.from(SHA256_IV);
    _BLAKE2s = class extends _BLAKE2 {
      constructor(opts = {}) {
        opts = checkOpts({}, opts, "opts", B2_KEYS);
        const olen = opts.dkLen === void 0 ? 32 : opts.dkLen;
        super(64, olen, Int32Array);
        // Internal state, same as SHA-256
        __publicField(this, "S", B2S_IV.slice());
        checkBlake2Opts(olen, opts, 32, 8, 8);
        let { key, personalization, salt } = opts;
        let keyLength = 0;
        if (key !== void 0) {
          abytes(key, void 0, "key");
          keyLength = key.length;
        }
        const H = this.S;
        H[0] ^= this.outputLen | keyLength << 8 | 1 << 16 | 1 << 24;
        if (salt !== void 0) {
          const slt = u32(copyBytes(salt));
          H[4] ^= swap8IfBE(slt[0]);
          H[5] ^= swap8IfBE(slt[1]);
        }
        if (personalization !== void 0) {
          const pers = u32(copyBytes(personalization));
          H[6] ^= swap8IfBE(pers[0]);
          H[7] ^= swap8IfBE(pers[1]);
        }
        if (key !== void 0) {
          const tmp = new Uint8Array(this.blockLen);
          tmp.set(key);
          this.update(tmp);
          clean(tmp);
        }
      }
      get() {
        return this.S;
      }
      // BEGIN generated BLAKE2s compression
      // Generated by test/misc/unrolled-blake2.js from RFC 7693 SIGMA. Do not edit by hand.
      // Loop form with binary `| 0` additions and separate `^=` before shifts; smaller than ten
      // unrolled rounds while keeping both V8 and JSC in int32 arithmetic.
      // prettier-ignore
      compress(msg, offset, isLast) {
        const length = this.length, H = this.S;
        let v0 = H[0], v1 = H[1], v2 = H[2], v3 = H[3];
        let v4 = H[4], v5 = H[5], v6 = H[6], v7 = H[7];
        let v8 = B2S_IV[0], v9 = B2S_IV[1], v10 = B2S_IV[2], v11 = B2S_IV[3];
        let v12 = B2S_IV[4] ^ (length | 0), v13 = B2S_IV[5] ^ (length / 4294967296 | 0);
        let v14 = isLast ? ~B2S_IV[6] : B2S_IV[6], v15 = B2S_IV[7];
        const S = BSIGMA;
        for (let j = 0; j < 160; j += 16) {
          v0 = (v0 + (msg[offset + S[j]] | 0) | 0) + v4 | 0;
          v1 = (v1 + (msg[offset + S[j + 2]] | 0) | 0) + v5 | 0;
          v2 = (v2 + (msg[offset + S[j + 4]] | 0) | 0) + v6 | 0;
          v3 = (v3 + (msg[offset + S[j + 6]] | 0) | 0) + v7 | 0;
          v12 ^= v0;
          v12 = v12 >>> 16 | v12 << 16;
          v13 ^= v1;
          v13 = v13 >>> 16 | v13 << 16;
          v14 ^= v2;
          v14 = v14 >>> 16 | v14 << 16;
          v15 ^= v3;
          v15 = v15 >>> 16 | v15 << 16;
          v8 = v8 + v12 | 0;
          v9 = v9 + v13 | 0;
          v10 = v10 + v14 | 0;
          v11 = v11 + v15 | 0;
          v4 ^= v8;
          v4 = v4 >>> 12 | v4 << 20;
          v5 ^= v9;
          v5 = v5 >>> 12 | v5 << 20;
          v6 ^= v10;
          v6 = v6 >>> 12 | v6 << 20;
          v7 ^= v11;
          v7 = v7 >>> 12 | v7 << 20;
          v0 = (v0 + (msg[offset + S[j + 1]] | 0) | 0) + v4 | 0;
          v1 = (v1 + (msg[offset + S[j + 3]] | 0) | 0) + v5 | 0;
          v2 = (v2 + (msg[offset + S[j + 5]] | 0) | 0) + v6 | 0;
          v3 = (v3 + (msg[offset + S[j + 7]] | 0) | 0) + v7 | 0;
          v12 ^= v0;
          v12 = v12 >>> 8 | v12 << 24;
          v13 ^= v1;
          v13 = v13 >>> 8 | v13 << 24;
          v14 ^= v2;
          v14 = v14 >>> 8 | v14 << 24;
          v15 ^= v3;
          v15 = v15 >>> 8 | v15 << 24;
          v8 = v8 + v12 | 0;
          v9 = v9 + v13 | 0;
          v10 = v10 + v14 | 0;
          v11 = v11 + v15 | 0;
          v4 ^= v8;
          v4 = v4 >>> 7 | v4 << 25;
          v5 ^= v9;
          v5 = v5 >>> 7 | v5 << 25;
          v6 ^= v10;
          v6 = v6 >>> 7 | v6 << 25;
          v7 ^= v11;
          v7 = v7 >>> 7 | v7 << 25;
          v0 = (v0 + (msg[offset + S[j + 8]] | 0) | 0) + v5 | 0;
          v1 = (v1 + (msg[offset + S[j + 10]] | 0) | 0) + v6 | 0;
          v2 = (v2 + (msg[offset + S[j + 12]] | 0) | 0) + v7 | 0;
          v3 = (v3 + (msg[offset + S[j + 14]] | 0) | 0) + v4 | 0;
          v15 ^= v0;
          v15 = v15 >>> 16 | v15 << 16;
          v12 ^= v1;
          v12 = v12 >>> 16 | v12 << 16;
          v13 ^= v2;
          v13 = v13 >>> 16 | v13 << 16;
          v14 ^= v3;
          v14 = v14 >>> 16 | v14 << 16;
          v10 = v10 + v15 | 0;
          v11 = v11 + v12 | 0;
          v8 = v8 + v13 | 0;
          v9 = v9 + v14 | 0;
          v5 ^= v10;
          v5 = v5 >>> 12 | v5 << 20;
          v6 ^= v11;
          v6 = v6 >>> 12 | v6 << 20;
          v7 ^= v8;
          v7 = v7 >>> 12 | v7 << 20;
          v4 ^= v9;
          v4 = v4 >>> 12 | v4 << 20;
          v0 = (v0 + (msg[offset + S[j + 9]] | 0) | 0) + v5 | 0;
          v1 = (v1 + (msg[offset + S[j + 11]] | 0) | 0) + v6 | 0;
          v2 = (v2 + (msg[offset + S[j + 13]] | 0) | 0) + v7 | 0;
          v3 = (v3 + (msg[offset + S[j + 15]] | 0) | 0) + v4 | 0;
          v15 ^= v0;
          v15 = v15 >>> 8 | v15 << 24;
          v12 ^= v1;
          v12 = v12 >>> 8 | v12 << 24;
          v13 ^= v2;
          v13 = v13 >>> 8 | v13 << 24;
          v14 ^= v3;
          v14 = v14 >>> 8 | v14 << 24;
          v10 = v10 + v15 | 0;
          v11 = v11 + v12 | 0;
          v8 = v8 + v13 | 0;
          v9 = v9 + v14 | 0;
          v5 ^= v10;
          v5 = v5 >>> 7 | v5 << 25;
          v6 ^= v11;
          v6 = v6 >>> 7 | v6 << 25;
          v7 ^= v8;
          v7 = v7 >>> 7 | v7 << 25;
          v4 ^= v9;
          v4 = v4 >>> 7 | v4 << 25;
        }
        H[0] ^= v0 ^ v8;
        H[1] ^= v1 ^ v9;
        H[2] ^= v2 ^ v10;
        H[3] ^= v3 ^ v11;
        H[4] ^= v4 ^ v12;
        H[5] ^= v5 ^ v13;
        H[6] ^= v6 ^ v14;
        H[7] ^= v7 ^ v15;
      }
      // END generated BLAKE2s compression
      destroy() {
        this.destroyed = true;
        clean(this.buffer32, this.S);
      }
    };
    blake2s = /* @__PURE__ */ blake2sWrap(
      /* @__PURE__ */ _createHasher((opts) => new _BLAKE2s(opts))
    );
  }
});

// ../dl/node_modules/@noble/hashes/hmac.js
var hmac_exports = {};
__export(hmac_exports, {
  _HMAC: () => _HMAC,
  hmac: () => hmac
});
var _HMAC, hmac;
var init_hmac = __esm({
  "../dl/node_modules/@noble/hashes/hmac.js"() {
    init_utils();
    _HMAC = class {
      constructor(hash, key) {
        __publicField(this, "oHash");
        __publicField(this, "iHash");
        __publicField(this, "blockLen");
        __publicField(this, "outputLen");
        __publicField(this, "canXOF", false);
        __publicField(this, "finished", false);
        __publicField(this, "destroyed", false);
        ahash(hash);
        abytes(key, void 0, "key");
        this.iHash = hash.create();
        if (typeof this.iHash.update !== "function")
          throw new Error("expected Hash instance");
        this.blockLen = this.iHash.blockLen;
        this.outputLen = this.iHash.outputLen;
        const blockLen = this.blockLen;
        const pad = new Uint8Array(blockLen);
        let hashedKey;
        let oHash;
        try {
          if (key.length > blockLen) {
            const keyHash = hash.create();
            try {
              hashedKey = new Uint8Array(_checkOutputLength(keyHash.outputLen));
              keyHash.update(key).digestInto(hashedKey);
            } finally {
              keyHash.destroy();
            }
          }
          pad.set(hashedKey ?? key);
          for (let i = 0; i < pad.length; i++)
            pad[i] ^= 54;
          this.iHash.update(pad);
          this.oHash = oHash = hash.create();
          for (let i = 0; i < pad.length; i++)
            pad[i] ^= 54 ^ 92;
          oHash.update(pad);
        } catch (error) {
          this.iHash.destroy();
          oHash?.destroy();
          throw error;
        } finally {
          clean(pad);
          if (hashedKey)
            clean(hashedKey);
        }
      }
      update(buf) {
        aexists(this);
        this.iHash.update(buf);
        return this;
      }
      digestInto(out) {
        aexists(this);
        aoutput(out, this);
        this.finished = true;
        const buf = out.subarray(0, this.outputLen);
        this.iHash.digestInto(buf);
        this.oHash.update(buf);
        this.oHash.digestInto(buf);
        this.destroy();
      }
      digest() {
        aexists(this);
        return _digestOutput(this);
      }
      _cloneInto(to) {
        const existing = to;
        to ||= Object.create(Object.getPrototypeOf(this), {});
        const { oHash, iHash, finished, destroyed, blockLen, outputLen, canXOF } = this;
        to = to;
        to.finished = finished;
        to.destroyed = destroyed;
        to.blockLen = blockLen;
        to.outputLen = outputLen;
        to.canXOF = canXOF;
        to.oHash = oHash._cloneInto(existing?.oHash);
        to.iHash = iHash._cloneInto(existing?.iHash);
        return to;
      }
      clone() {
        return this._cloneInto();
      }
      destroy() {
        this.destroyed = true;
        this.oHash.destroy();
        this.iHash.destroy();
      }
    };
    hmac = /* @__PURE__ */ (() => {
      const hmac_ = ((hash, key, message) => _hashOnce(new _HMAC(hash, key), message));
      hmac_.create = (hash, key) => new _HMAC(hash, key);
      return hmac_;
    })();
  }
});

// birlesik.js
var { ItemView, MarkdownRenderer, Notice, Platform, Plugin, PluginSettingTab, Setting, requestUrl } = require("obsidian");
var PC = Platform.isDesktopApp;
var [{ execFile }, fs, os, path] = PC ? [require("child_process"), require("fs"), require("os"), require("path")] : [{}];
var OKUR = /* @__PURE__ */ new Set(["noktalar", "cizgiler", "oku", "kesfet", "bosluklar", "gecmis"]);
var SISTEM = /^sistem (bellek|surecler|dizin \/notlar|dosya \/notlar\/[\w-]+(\.[\w-]+)*\.lua)$/;
var VARSAYILAN = { kaynak: PC ? "klasor" : "kapi", kopru: "", python: "", motor: "", klasor: "", sshHost: "", sshPython: "" };
var ESKI = 6e4;
var ANLAM = { "=": "same claim", "≈": "partly the same", "≠": "contradicts", "-": "linked", "?": "unknown relationship" };
var yol = (y) => y.trim().replace(/^~(?=\/|$)/, os.homedir());
var satirlar = (t) => t.split("\n").filter((s) => s.includes("	")).map((s) => s.split("	"));
function parseBoardCard(prefix) {
  let text = prefix.replace(/^\uFEFF/, '').replace(/\r\n/g, '\n');
  if (text.startsWith('---\n')) {
    const end = text.indexOf('\n---\n', 3);
    if (end < 0) return;
    text = text.slice(end + 5);
  }
  const block = /^```lua dugerior\nreturn \{\n([^{}]*?)\n\}\n```[ \t]*(?:\n|$)/.exec(text.trimStart());
  if (!block) return;
  const card = {};
  const lines = block[1].split('\n');
  for (const [i, line] of lines.entries()) {
    if (i < lines.length - 1 && !line.trimEnd().endsWith(',')) return;
    const metric = /^ *([A-Za-z_][A-Za-z0-9_]{0,31}) *= *(-?\d{1,9}(?:\.\d{1,6})?),? *$/.exec(line);
    if (metric && !/^(?:summary|condition|result|evidence|next|rerun|check)$/.test(metric[1])) {
      if (Object.hasOwn(card, metric[1])) return;
      card[metric[1]] = Number(metric[2]);
      continue;
    }
    const check = /^ *check *= *function\(n\) return ([^"\\\x00-\x1f]{1,160}) end,? *$/u.exec(line);
    if (check && !Object.hasOwn(card, "check")) { card.check = check[1]; continue; } // shown as text, only the board runs it
    const pair = /^ *(summary|condition|result|evidence|next|rerun) *= *"([^"\\\x00-\x1f]{1,160})",? *$/u.exec(line);
    if (!pair || Object.hasOwn(card, pair[1]) || !pair[2].trim()) return;
    card[pair[1]] = pair[2].trim();
  }
  if (card.summary) return card;
}

function registerBoardPacks(plugin) {
  const { Modal } = require("obsidian");

  function resolveEnv() {
    if (!PC) throw new Error("Memory packs are only supported on desktop.");
    const cfg = plugin.ayar || {};
    if (cfg.kaynak !== "kopru") throw new Error("Memory packs require the local bridge source in Dugerior settings.");
    const bridge = yol(cfg.kopru || "");
    if (!bridge || !path.isAbsolute(bridge)) throw new Error("Set an absolute bridge path in Dugerior settings.");
    if (!fs.existsSync(bridge)) throw new Error(`Bridge file missing: ${bridge}`);
    const adapter = plugin.app && plugin.app.vault && plugin.app.vault.adapter;
    const basePath = adapter && typeof adapter.getBasePath === "function" ? adapter.getBasePath() : "";
    if (!basePath || !plugin.manifest || !plugin.manifest.dir) throw new Error("Cannot resolve plugin directory.");
    const script = path.join(basePath, plugin.manifest.dir, "memory_pack.py");
    if (!fs.existsSync(script)) throw new Error(`Pack script missing: ${script}`);
    const python = yol(cfg.python || "") || ["/opt/homebrew/bin/python3", "/usr/local/bin/python3", "/usr/bin/python3"].find((p) => fs.existsSync(p)) || "python3";
    return { python, script, bridge };
  }

  function runPack(action, archive, extraArgs = []) {
    const { python, script, bridge } = resolveEnv();
    const args = ["-I", "-B", script, bridge, action, archive, ...extraArgs];
    return new Promise((resolve, reject) => {
      execFile(python, args, { windowsHide: true, maxBuffer: 10 * 1024 * 1024 }, (err, stdout, stderr) => {
        const errMsg = (stderr || "").trim();
        if (err) return reject(new Error(errMsg || err.message || `Pack action ${action} failed.`));
        const out = (stdout || "").trim();
        if (!out) return reject(new Error(errMsg || `Empty output from ${action}.`));
        try {
          resolve(JSON.parse(out));
        } catch {
          reject(new Error(errMsg || `Invalid JSON output from ${action}.`));
        }
      });
    });
  }

  async function fetchBoardNotes() {
    if (!plugin.kaynak || plugin.kaynak.noktalar == null) throw new Error("Local bridge source is unavailable.");
    const src = plugin.kaynak.noktalar;
    const raw = typeof src === "function" ? await src.call(plugin.kaynak) : await src;
    const rows = Array.isArray(raw) ? raw : typeof raw === "string" ? satirlar(raw) : [];
    const seen = new Set();
    const notes = [];
    for (const row of rows) {
      if (!Array.isArray(row) || row.length <= 4) continue;
      const name = String(row[4] == null ? "" : row[4]).trim().replace(/\.md$/i, "");
      if (name && !seen.has(name)) {
        seen.add(name);
        notes.push(name);
      }
    }
    return notes;
  }

  class PublishMemoryModal extends Modal {
    onOpen() {
      this.closed = false;
      let busy = false;
      const checkboxes = [];
      const { contentEl } = this;
      contentEl.empty();
      contentEl.createEl("h2", { text: "Publish Memory" });

      const countEl = contentEl.createEl("div", { text: "Loading notes..." });
      countEl.style.marginBottom = "8px";

      const listEl = contentEl.createDiv();
      listEl.style.maxHeight = "240px";
      listEl.style.overflowY = "auto";
      listEl.style.border = "1px solid var(--background-modifier-border)";
      listEl.style.borderRadius = "6px";
      listEl.style.padding = "8px";
      listEl.style.marginBottom = "12px";

      const destLabel = contentEl.createEl("label", { text: "Destination archive (.dugerior.zip absolute path)" });
      destLabel.style.display = "block";
      destLabel.style.marginBottom = "4px";

      const destInput = contentEl.createEl("input", {
        type: "text",
        attr: { placeholder: "/absolute/path/to/memory.dugerior.zip" },
      });
      destInput.style.width = "100%";
      destInput.style.marginBottom = "10px";

      const statusEl = contentEl.createDiv();
      statusEl.style.minHeight = "1.2em";
      statusEl.style.marginBottom = "10px";

      const actionsEl = contentEl.createDiv();
      actionsEl.style.display = "flex";
      actionsEl.style.justifyContent = "flex-end";
      actionsEl.style.gap = "8px";

      const cancelBtn = actionsEl.createEl("button", { text: "Cancel" });
      const publishBtn = actionsEl.createEl("button", { text: "Publish", cls: "mod-cta" });
      publishBtn.disabled = true;

      const setStatus = (msg, isError) => {
        statusEl.textContent = msg || "";
        statusEl.style.color = isError ? "var(--text-error)" : "var(--text-muted)";
      };

      const updateCount = () => {
        const selected = checkboxes.filter((c) => c.checked).length;
        countEl.textContent = `Select notes to publish (${selected} of ${checkboxes.length} selected)`;
      };

      const setBusy = (next) => {
        busy = next;
        destInput.disabled = next;
        publishBtn.disabled = next || checkboxes.length === 0;
        for (const cb of checkboxes) cb.disabled = next;
      };

      cancelBtn.addEventListener("click", () => this.close());

      publishBtn.addEventListener("click", async () => {
        if (busy) return;
        const selected = checkboxes.filter((c) => c.checked).map((c) => c.value);
        if (selected.length === 0) {
          setStatus("Select at least one note to publish.", true);
          return;
        }
        const dest = yol(destInput.value || "");
        if (!dest || !path.isAbsolute(dest)) {
          setStatus("Enter an absolute destination path.", true);
          return;
        }
        if (!dest.endsWith(".dugerior.zip")) {
          setStatus("Destination path must end with .dugerior.zip.", true);
          return;
        }
        if (fs.existsSync(dest)) {
          setStatus("Destination file already exists. Overwriting is not allowed.", true);
          return;
        }
        if (!fs.existsSync(path.dirname(dest))) {
          setStatus("Destination directory does not exist.", true);
          return;
        }
        setBusy(true);
        setStatus("Publishing memory pack...", false);
        try {
          await runPack("board-publish", dest, selected);
          new Notice(`Published ${selected.length} note(s) to ${dest}`);
          if (!this.closed) this.close();
        } catch (err) {
          const msg = err && err.message ? err.message : String(err);
          if (!this.closed) setStatus(msg, true);
          new Notice(`Publish failed: ${msg}`);
        } finally {
          if (!this.closed) setBusy(false);
        }
      });

      fetchBoardNotes()
        .then((notes) => {
          if (this.closed) return;
          listEl.empty();
          if (notes.length === 0) {
            countEl.textContent = "No notes available on the board.";
            listEl.createEl("div", { text: "No notes found." });
            publishBtn.disabled = true;
            return;
          }
          for (const name of notes) {
            const row = listEl.createEl("label");
            row.style.display = "flex";
            row.style.alignItems = "center";
            row.style.gap = "8px";
            row.style.padding = "3px 0";
            const cb = row.createEl("input", { type: "checkbox" });
            cb.checked = false;
            cb.value = name;
            cb.addEventListener("change", updateCount);
            row.createEl("span", { text: name });
            checkboxes.push(cb);
          }
          updateCount();
          publishBtn.disabled = false;
        })
        .catch((err) => {
          if (this.closed) return;
          const msg = err && err.message ? err.message : String(err);
          countEl.textContent = "Failed to load notes.";
          setStatus(msg, true);
          publishBtn.disabled = true;
        });
    }

    onClose() {
      this.closed = true;
      this.contentEl.empty();
    }
  }

  class ImportMemoryModal extends Modal {
    onOpen() {
      this.closed = false;
      let busy = false;
      let preview = null;
      let reqId = 0;

      const { contentEl } = this;
      contentEl.empty();
      contentEl.createEl("h2", { text: "Import Memory" });

      const pathLabel = contentEl.createEl("label", { text: "Archive path (absolute)" });
      pathLabel.style.display = "block";
      pathLabel.style.marginBottom = "4px";

      const pathRow = contentEl.createDiv();
      pathRow.style.display = "flex";
      pathRow.style.gap = "8px";
      pathRow.style.marginBottom = "10px";

      const pathInput = pathRow.createEl("input", {
        type: "text",
        attr: { placeholder: "/absolute/path/to/memory.dugerior.zip" },
      });
      pathInput.style.flex = "1";

      const previewBtn = pathRow.createEl("button", { text: "Preview" });

      const statusEl = contentEl.createDiv();
      statusEl.style.minHeight = "1.2em";
      statusEl.style.marginBottom = "10px";

      const previewBox = contentEl.createDiv();
      previewBox.style.display = "none";
      previewBox.style.marginBottom = "12px";

      const actionsEl = contentEl.createDiv();
      actionsEl.style.display = "flex";
      actionsEl.style.justifyContent = "flex-end";
      actionsEl.style.gap = "8px";

      const cancelBtn = actionsEl.createEl("button", { text: "Cancel" });
      const confirmBtn = actionsEl.createEl("button", { text: "Confirm Import", cls: "mod-cta" });
      confirmBtn.disabled = true;

      const setStatus = (msg, isError) => {
        statusEl.textContent = msg || "";
        statusEl.style.color = isError ? "var(--text-error)" : "var(--text-muted)";
      };

      const invalidate = () => {
        reqId += 1;
        preview = null;
        previewBox.empty();
        previewBox.style.display = "none";
        confirmBtn.disabled = true;
      };

      const setBusy = (next) => {
        busy = next;
        pathInput.disabled = next;
        previewBtn.disabled = next;
        confirmBtn.disabled = next || !preview;
      };

      pathInput.addEventListener("input", () => {
        if (busy) return;
        invalidate();
        setStatus("", false);
      });

      cancelBtn.addEventListener("click", () => this.close());

      previewBtn.addEventListener("click", async () => {
        if (busy) return;
        invalidate();
        const archive = yol(pathInput.value || "");
        if (!archive || !path.isAbsolute(archive)) {
          setStatus("Enter an absolute archive path.", true);
          return;
        }
        if (!fs.existsSync(archive) || !fs.statSync(archive).isFile()) {
          setStatus(`Archive file not found: ${archive}`, true);
          return;
        }
        const myReq = ++reqId;
        setBusy(true);
        setStatus("Previewing archive...", false);
        try {
          const data = await runPack("board-preview", archive, []);
          if (this.closed || myReq !== reqId) return;
          const digest = data && typeof data.digest === "string" ? data.digest.trim() : "";
          const files = data && Array.isArray(data.files) ? data.files : null;
          if (!digest || !files) throw new Error("Invalid preview response from memory_pack.py.");
          preview = { archive, digest, files };

          previewBox.empty();
          previewBox.style.display = "block";
          const digestEl = previewBox.createEl("div", { text: `Digest: ${digest}` });
          digestEl.style.fontFamily = "var(--font-monospace)";
          digestEl.style.fontSize = "12px";
          digestEl.style.wordBreak = "break-all";
          digestEl.style.marginBottom = "8px";

          const listEl = previewBox.createDiv();
          listEl.style.maxHeight = "220px";
          listEl.style.overflowY = "auto";
          listEl.style.border = "1px solid var(--background-modifier-border)";
          listEl.style.borderRadius = "6px";
          listEl.style.padding = "8px";

          if (files.length === 0) {
            listEl.createEl("div", { text: "No files in archive." });
          } else {
            for (const f of files) {
              const item = listEl.createDiv();
              item.style.padding = "4px 0";
              item.style.borderBottom = "1px solid var(--background-modifier-border)";
              item.createEl("div", { text: String(f && f.path ? f.path : "") });
              const hashEl = item.createEl("div", { text: String(f && f.sha256 ? f.sha256 : "") });
              hashEl.style.fontFamily = "var(--font-monospace)";
              hashEl.style.fontSize = "11px";
              hashEl.style.color = "var(--text-muted)";
              hashEl.style.wordBreak = "break-all";
            }
          }
          setStatus(`Preview ready: ${files.length} file(s). Click Confirm Import to apply.`, false);
        } catch (err) {
          if (this.closed || myReq !== reqId) return;
          invalidate();
          const msg = err && err.message ? err.message : String(err);
          setStatus(msg, true);
          new Notice(`Preview failed: ${msg}`);
        } finally {
          if (!this.closed && myReq === reqId) setBusy(false);
        }
      });

      confirmBtn.addEventListener("click", async () => {
        if (busy || !preview) return;
        const current = yol(pathInput.value || "");
        if (current !== preview.archive) {
          invalidate();
          setStatus("Archive path changed. Run Preview again before importing.", true);
          return;
        }
        const { archive, digest } = preview;
        reqId += 1;
        setBusy(true);
        setStatus("Importing memory pack...", false);
        try {
          await runPack("board-import", archive, [digest]);
          if (typeof plugin.hepsiniYenile === "function") await plugin.hepsiniYenile();
          new Notice(`Imported memory pack from ${archive}`);
          if (!this.closed) this.close();
        } catch (err) {
          const msg = err && err.message ? err.message : String(err);
          invalidate();
          if (!this.closed) setStatus(msg, true);
          new Notice(`Import failed: ${msg}`);
        } finally {
          if (!this.closed) setBusy(false);
        }
      });
    }

    onClose() {
      this.closed = true;
      this.contentEl.empty();
    }
  }

  plugin.addCommand({
    id: "publish-memory",
    name: "Publish Memory",
    callback: () => {
      try {
        resolveEnv();
        new PublishMemoryModal(plugin.app).open();
      } catch (err) {
        new Notice(err && err.message ? err.message : String(err));
      }
    },
  });

  plugin.addCommand({
    id: "import-memory",
    name: "Import Memory",
    callback: () => {
      try {
        resolveEnv();
        new ImportMemoryModal(plugin.app).open();
      } catch (err) {
        new Notice(err && err.message ? err.message : String(err));
      }
    },
  });
}

var Kaynak = class {
  constructor(ayar, giris) {
    this.ayar = ayar;
    this.giris = giris;
    this.bekleyen = [];
    this.mesgul = false;
  }
  // Kart aynı anda tek oturum yürütür, istekler sıraya girer. Tıklanan not öne geçer: harita okunurken beklemesin.
  sor(...komut) {
    return new Promise((tamam, olmadi) => {
      const is = { komut, tamam, olmadi };
      if (komut[0] === "oku") this.bekleyen.unshift(is);
      else this.bekleyen.push(is);
      this.yurut();
    });
  }
  async yurut() {
    if (this.mesgul) return;
    this.mesgul = true;
    for (let is; is = this.bekleyen.shift(); ) {
      try {
        is.tamam(await this.calistir(is.komut, is.markdown));
      } catch (e) {
        is.olmadi(e);
      }
    }
    this.mesgul = false;
  }
  calistir(komut, markdown) {
    const trial = markdown && komut.length === 2 && komut[0] === "yaz" && /^run-[a-f0-9]{32}$/.test(komut[1]);
    if (!trial && !OKUR.has(komut[0]) && !SISTEM.test(komut.join(" "))) throw new Error(`Command not allowed: ${komut[0]}`);
    if (komut.some((k) => /\s/.test(k) || k.startsWith("-"))) throw new Error("Note names cannot contain spaces or start with a hyphen.");
    const a = this.ayar;
    if (a.kaynak === "kapi") {
      const g = this.giris();
      if (!g) throw new Error('Add your board connection in Dugerior settings.');
      return kapidanSor(g.adres, g.anahtar, komut.join(" "), 9e4, markdown);
    }
    if (!PC) throw new Error('Desktop only. Select the board relay in settings.');
    const ortam = { ...process.env };
    let program, girdi;
    if (a.kaynak === "kopru") {
      if (!a.kopru) throw new Error("Set the bridge path in Dugerior settings.");
      program = yol(a.python) || ["/opt/homebrew/bin/python3", "/usr/local/bin/python3", "/usr/bin/python3"].find((p) => fs.existsSync(p)) || "python3";
      girdi = [yol(a.kopru), ...komut];
      if (!fs.existsSync(girdi[0])) throw new Error(`Bridge file missing: ${girdi[0]}`);
    } else {
      const home = path.join(os.homedir(), ".dugerior");
      program = path.join(home, "app", "engine", process.platform + "-" + process.arch);
      if (!fs.existsSync(program)) throw new Error("Run Dugerior setup or select an ESP32 connection.");
      const notes = JSON.parse(fs.readFileSync(path.join(home, "config.json"), "utf8")).notes;
      if (!path.isAbsolute(notes)) throw new Error("Run Dugerior setup to configure your notes folder.");
      girdi = ["-d", notes, ...komut];
      ortam.HAFIZA_DIZIN = "";
    }
    return new Promise((tamam, olmadi) => {
      const p = execFile(program, girdi, { env: ortam, timeout: 9e4, maxBuffer: 1 << 25 }, (hata, cikti, hataMetni) => {
        if (!hata) return tamam(cikti);
        olmadi(new Error(hata.killed ? "No response after 90 seconds." : hataMetni.trim().split("\n").pop() || hata.message));
      });
      p.stdin.on("error", () => {
      });
      p.stdin.end(markdown);
    });
  }
  async card(name, text) {
    if (this.ayar.kaynak === "klasor") {
      const home = path.join(os.homedir(), ".dugerior");
      const reader = path.join(home, "app", "card.js");
      if (!fs.existsSync(reader)) return;
      const { notes } = JSON.parse(fs.readFileSync(path.join(home, "config.json"), "utf8"));
      return require(reader).readCard(notes, name);
    }
    if (text === undefined) {
      const chunk = await this.sor("oku", name, "1");
      text = chunk.slice(chunk.indexOf("\n") + 1);
    }
    return parseBoardCard(text.slice(0, 4096));
  }
  async saveTrial(markdown) {
    if (this.ayar.kaynak !== "kopru" && this.ayar.kaynak !== "kapi") throw new Error("Select a board first.");
    if (!parseBoardCard(markdown)?.rerun || bayt(markdown).length > 4096) throw new Error("Invalid trial card.");
    const name = "run-" + onalti(rastgele(16));
    await new Promise((tamam, olmadi) => {
      this.bekleyen.push({ komut: ["yaz", name], markdown, tamam, olmadi });
      this.yurut();
    });
    return name;
  }
  async noktalar() {
    return satirlar(await this.sor("noktalar")).slice(1);
  }
  async harita(nokta) {
    const cizgi = satirlar(await this.sor("cizgiler"));
    const sayi = (s) => /^-?\d+$/.test(s) ? Number(s) : null, no = /* @__PURE__ */ new Map();
    const notlar = nokta.map(([, , rawScore, , ad], i) => {
      const [, b, h] = /^(-?\d+|-)\/(-?\d+|-)$/.exec(rawScore) || [];
      no.set(ad, i);
      const puan = { basari: sayi(b ?? ""), hiz: sayi(h ?? "") };
      const rating = ["unscored", "partial", "scored"][Object.values(puan).filter(Number.isFinite).length];
      return { ad, derece: 0, puan, rating, relation: "unlinked" };
    });
    const baglar = cizgi.filter(([a, , b]) => a !== b && no.has(a) && no.has(b)).map(([a, tur, b]) => {
      for (const name of [a,b]) {
        const n = notlar[no.get(name)];
        n.derece++;
        if (tur !== "-") n.relation = "claims";
        else if (n.relation === "unlinked") n.relation = "plain";
      }
      return [no.get(a), no.get(b), tur];
    });
    return { notlar, baglar, eksenler: { yatay: { ad: "speed", arti: "fast", eksi: "slow" }, dikey: { ad: "success", arti: "successful", eksi: "unsuccessful" } } };
  }
  // İlk satır motorun başlığıdır. İşaret satırları ayrıca gösterildiği için metinden çıkar.
  async not(ad) {
    const t = await this.sor("oku", ad, "hepsi");
    return t.slice(t.indexOf("\n") + 1).replace(/^\s*Brain-Eq:.*$\n?/gm, "").trim();
  }
  async bulgular() {
    const coz = (t) => satirlar(t).map((s) => ({ a: s[1], b: s[3], isaret: s[2], kanit: (s.at(-1) || "").replace(/^\|\s*/, ""), tur: s[0] }));
    const kesin = coz(await this.sor("kesfet")), tur = (...t) => kesin.filter((k) => t.includes(k.tur));
    const bosluk = satirlar(await this.sor("bosluklar")).map((s) => ({ a: s[1], b: s[2], isaret: "…", kanit: (s.at(-1) || "").replace(/^\|\s*/, "") }));
    return { celiski: tur("çelişki", "contradiction"), sonuc: tur("sonuç", "conclusion"), soru: tur("soru", "question"), bosluk };
  }
  // Yapay zekânın karttaki çalışma alanı: durum, kayıtlı Lua programları, son çalıştırmalar ve not değişiklikleri.
  async durum() {
    const response = await this.sor("sistem", "bellek");
    const match = /(?:total|toplam) (\d+) KB, (?:free|bos) (\d+) KB, (?:processes|surec) (\d+), (?:uptime|acik kalma) (\d+)/.exec(response);
    if (!match) return null;
    const [, total, free, processes, uptime] = match.map(Number);
    return { total, free, processes, uptime };
  }
  async programlar() {
    return (await this.sor("sistem", "dizin", "/notlar")).split("\n").map((x) => x.trim()).filter((x) => SISTEM.test(`sistem dosya /notlar/${x}`)).sort();
  }
  program(ad) {
    return this.sor("sistem", "dosya", `/notlar/${ad}`);
  }
  async degisiklikler() {
    return satirlar(await this.sor("gecmis")).slice(0, 30).map(([, an, kim, is, dosya]) => ({ an, kim, is, ad: (dosya || "").replace(/\.md$/, "") }));
  }
  // Köprü çalıştırdığı Lua kodunu yanındaki bu deftere yazarsa burada görünür. Satır başına bir JSON: an, kod, cikti, hata.
  calistirmalar() {
    if (!PC || !this.ayar.kopru) return null;
    let t;
    try {
      t = fs.readFileSync(path.join(path.dirname(yol(this.ayar.kopru)), "betik-gunluk.jsonl"), "utf8");
    } catch {
      return null;
    }
    return t.split("\n").slice(-200).flatMap((x) => {
      try {
        const o = JSON.parse(x);
        return typeof o?.kod === "string" ? [o] : [];
      } catch {
        return [];
      }
    }).slice(-20).reverse();
  }
};
var { x25519: x255192 } = (init_ed25519(), __toCommonJS(ed25519_exports));
var { chacha20poly1305: chacha20poly13052 } = (init_chacha(), __toCommonJS(chacha_exports));
var { blake2b: blake2b2 } = (init_blake2(), __toCommonJS(blake2_exports));
var { hmac: hmac2 } = (init_hmac(), __toCommonJS(hmac_exports));
var bayt = (s) => new TextEncoder().encode(s);
var BOS = new Uint8Array(0);
var birlestir = (...p) => {
  const c = new Uint8Array(p.reduce((n, x) => n + x.length, 0));
  let i = 0;
  for (const x of p) {
    c.set(x, i);
    i += x.length;
  }
  return c;
};
var onalti = (b) => Array.from(b, (x) => x.toString(16).padStart(2, "0")).join("");
var cozOnalti = (s) => Uint8Array.from(s.match(/../g), (x) => parseInt(x, 16));
var rastgele = (n) => crypto.getRandomValues(new Uint8Array(n));
var ozet = (...p) => blake2b2(birlestir(...p));
var sifre = (k, n, ek) => {
  const s = new Uint8Array(12);
  new DataView(s.buffer).setUint32(4, n, true);
  return chacha20poly13052(k, s, ek);
};
var ac = (k, n, c, ek) => {
  try {
    return sifre(k, n, ek).decrypt(c);
  } catch {
    throw new Error("Could not verify the board response. Check your key.");
  }
};
function hkdf(ck, girdi, adet) {
  const g = hmac2(blake2b2, ck, girdi), c = [];
  for (let i = 1, son = BOS; i <= adet; i++) c.push(son = hmac2(blake2b2, g, birlestir(son, Uint8Array.of(i))));
  return c;
}
var KODLAR = { 404: "Check the relay address.", 429: "Board busy. Try again shortly.", 503: "The board is offline." };
async function kapidanSor(adres, anahtar, satir, sure = 9e4, markdown = "") {
  const url = `${adres.replace(/\/+$/, "")}/${onalti(rastgele(16))}`, son = Date.now() + sure;
  let gelen = BOS, bitti = false;
  const iste = async (method, b) => {
    let r;
    try {
      r = await requestUrl({ url, method, contentType: "application/octet-stream", body: b.buffer, throw: false });
    } catch {
      throw new Error("Cannot reach the relay. Check your internet connection.");
    }
    if (r.status >= 400) throw new Error(KODLAR[r.status] || `Relay error ${r.status}.`);
    if (Object.entries(r.headers).some(([k, v]) => k.toLowerCase() === "x-bitti" && v === "1")) bitti = true;
    return new Uint8Array(r.arrayBuffer);
  };
  let giden = BOS;
  const al = async (n) => {
    while (gelen.length < n) {
      if (bitti) throw new Error("Connection lost. Check your key or wait for the board to restart.");
      if (Date.now() > son) throw new Error("The board timed out.");
      const b = giden;
      giden = BOS;
      gelen = birlestir(gelen, await iste("POST", b));
    }
    const c = gelen.slice(0, n);
    gelen = gelen.slice(n);
    return c;
  };
  const ileti = async () => {
    const [a, b] = await al(2);
    return al(a << 8 | b);
  };
  const yolla = (b) => {
    giden = birlestir(giden, Uint8Array.of(b.length >> 8, b.length & 255), b);
  };
  try {
    const ad = new Uint8Array(64);
    ad.set(bayt("Noise_NNpsk0_25519_ChaChaPoly_BLAKE2b"));
    let h = ozet(ad, Uint8Array.of(0x73,0x79,0x6e,0x61,0x70,0x4f,0x53,0x2d,0x31) /* fixed v1 prologue */), ck = ad, k, t;
    [ck, t, k] = hkdf(ck, anahtar, 3);
    h = ozet(h, t);
    const ozel = rastgele(32), e = x255192.getPublicKey(ozel);
    h = ozet(h, e);
    [ck, k] = hkdf(ck, e, 2);
    const c = sifre(k.slice(0, 32), 0, h).encrypt(BOS);
    h = ozet(h, c);
    yolla(birlestir(e, c));
    const m = await ileti();
    if (m.length !== 48) throw new Error("Unexpected board response.");
    const o = m.slice(0, 32);
    h = ozet(h, o);
    [ck, k] = hkdf(ck, o, 2);
    [ck, k] = hkdf(ck, x255192.getSharedSecret(ozel, o), 2);
    ac(k.slice(0, 32), 0, m.slice(32), h);
    const [gonder, oku] = hkdf(ck, BOS, 2).map((x) => x.slice(0, 32));
    const b = bayt(satir + "\n");
    if (b.length > 500) throw new Error("Command too long.");
    const request = birlestir(b, bayt(markdown));
    let frame = 0;
    for (let pos = 0; pos < request.length; pos += 512) {
      yolla(sifre(gonder, frame++).encrypt(birlestir(Uint8Array.of(0), request.slice(pos, pos + 512))));
    }
    if (!satir.startsWith("sistem ")) yolla(sifre(gonder, frame).encrypt(Uint8Array.of(1)));
    let cevap = [];
    for (let i = 0; ; i++) {
      const p = ac(oku, i, await ileti());
      if (p[0] !== 1) {
        cevap.push(p.slice(1));
        continue;
      }
      cevap = new TextDecoder().decode(birlestir(...cevap));
      if (p[1]) throw new Error(cevap.trim() || `Board error (${p[1]}).`);
      return cevap;
    }
  } finally {
    if (!bitti) iste("DELETE", BOS).catch(() => {
    });
  }
}
function kumele(N, cizgiler) {
  let uye = Array.from({ length: N }, (_, i) => i), adet = N, ag = Array.from({ length: N }, () => /* @__PURE__ */ new Map());
  const ekle = (g, a, b, w) => g[a].set(b, (g[a].get(b) || 0) + w);
  for (const { a, b } of cizgiler) {
    ekle(ag, a, b, 1);
    ekle(ag, b, a, 1);
  }
  const m2 = cizgiler.length * 2 || 1;
  for (let kat = 0; kat < 10; kat++) {
    const k = ag.map((g) => [...g.values()].reduce((x, y) => x + y, 0)), ev = k.map((_, i) => i), top = [...k];
    let oynadi = false;
    for (let tur = 0, degisti = true; degisti && tur < 30; tur++) {
      degisti = false;
      for (let i = 0; i < adet; i++) {
        const w = /* @__PURE__ */ new Map([[ev[i], 0]]);
        for (const [j, x] of ag[i]) if (j !== i) w.set(ev[j], (w.get(ev[j]) || 0) + x);
        top[ev[i]] -= k[i];
        let en = ev[i], puan = w.get(en) - k[i] * top[en] / m2;
        for (const [e, x] of w) {
          const p = x - k[i] * top[e] / m2;
          if (p > puan + 1e-9) {
            puan = p;
            en = e;
          }
        }
        top[en] += k[i];
        if (en !== ev[i]) {
          ev[i] = en;
          degisti = oynadi = true;
        }
      }
    }
    if (!oynadi) break;
    const no = /* @__PURE__ */ new Map();
    for (const e of ev) if (!no.has(e)) no.set(e, no.size);
    const yeni = Array.from({ length: no.size }, () => /* @__PURE__ */ new Map());
    ag.forEach((g, i) => {
      for (const [j, x] of g) ekle(yeni, no.get(ev[i]), no.get(ev[j]), x);
    });
    uye = uye.map((u) => no.get(ev[u]));
    ag = yeni;
    adet = no.size;
  }
  const boy = /* @__PURE__ */ new Map();
  for (const u of uye) boy.set(u, (boy.get(u) || 0) + 1);
  const sira = [...boy].filter(([, n]) => n > 2).sort((a, b) => b[1] - a[1] || a[0] - b[0]).map(([u]) => u);
  return uye.map((u) => sira.indexOf(u));
}
var RENKLER = ["purple", "orange", "green", "pink", "cyan", "yellow", "blue"];
function haritaCiz(alan, veri, notAc, info) {
  const svgEl = (tag, attr) => {
    const el = alan.ownerDocument.createElementNS("http://www.w3.org/2000/svg", tag);
    for (const [k2, v] of Object.entries(attr || {})) el.setAttribute(k2, v);
    return el;
  };
  const sayiMi = (v) => typeof v === "number" && Number.isFinite(v), sik = (v, a, b) => Math.max(a, Math.min(b, v));
  const { yatay, dikey } = veri.eksenler, notlar = veri.notlar, N = notlar.length;
  const puanYaz = (v) => sayiMi(v) ? (v > 0 ? "+" : v < 0 ? "−" : "") + Math.abs(v) : "unscored";
  const puanSatiri = (n) => sayiMi(n.puan.basari) || sayiMi(n.puan.hiz) ? `${yatay.ad} ${puanYaz(n.puan.hiz)} · ${dikey.ad} ${puanYaz(n.puan.basari)}` : "unscored";
  const etiketMetin = notlar.map((n) => {
    const s = n.ad.replace(/^\d{4}-\d{2}-\d{2}-(?=.)/, "");
    return s.length > 22 ? s.slice(0, 21) + "…" : s;
  });
  const r0 = notlar.map((n) => Math.min(8.5, 2.2 + 0.95 * Math.sqrt(n.derece)));
  const panel = () => sik(Math.min(alan.clientWidth, alan.clientHeight) / 760, 0.6, 1);
  const kalem = alan.ownerDocument.createElement("canvas").getContext("2d");
  kalem.font = `100px ${getComputedStyle(alan).fontFamily}`;
  const enler = etiketMetin.map((s) => kalem.measureText(s).width / 100);
  const etiketSirasi = notlar.map((_, i) => i).sort((a, b) => notlar[b].derece - notlar[a].derece || a - b);
  const agir = { "-": 0, "=": 1, "≈": 2, "≠": 3 }, komsular = notlar.map(() => /* @__PURE__ */ new Map()), tekil = /* @__PURE__ */ new Map();
  for (const [a, b, tur] of veri.baglar) {
    if (a === b) continue;
    const an = a < b ? a + ":" + b : b + ":" + a, e = tekil.get(an);
    if (!e) tekil.set(an, { a, b, tur });
    else if (agir[tur] > agir[e.tur]) e.tur = tur;
    komsular[a].set(b, 1);
    komsular[b].set(a, 1);
  }
  const cizgiler = [...tekil.values()].sort((x, y) => (agir[x.tur] || 0) - (agir[y.tur] || 0));
  const kume = kumele(N, cizgiler), kumeler = Array.from({ length: Math.max(-1, ...kume) + 1 }, () => []);
  kume.forEach((g, i) => {
    if (g >= 0) kumeler[g].push(i);
  });
  const X = new Float64Array(N), Y = new Float64Array(N), yariCap = new Float64Array(N);
  let DW = 1e3, DH = 1e3, ux = 1, uy = 1;
  const yerles = (W, H, m) => {
    const oran = Math.max(0.6, Math.min(1.7, (W - 2 * m) / (H - 2 * m))), boy = 1e3 * Math.sqrt(Math.max(1, N / 60)), ALTIN = Math.PI * (3 - Math.sqrt(5));
    DW = boy * Math.sqrt(oran);
    DH = boy / Math.sqrt(oran);
    const px1 = 1 / Math.min((W - 2 * m) / DW, (H - 2 * m) / DH);
    const OX = DW / 2, OY = DH / 2, hx = new Float64Array(N), hy = new Float64Array(N);
    ux = uy = Math.min(DW, DH) / 21;
    for (let i = 0; i < N; i++) yariCap[i] = r0[i] * panel() * px1;
    const ARA = Math.min(32 * px1, 72);
    const px = notlar.map((n) => sayiMi(n.puan.hiz) ? OX + n.puan.hiz * ux : NaN);
    const py = notlar.map((n) => sayiMi(n.puan.basari) ? OY - n.puan.basari * uy : NaN);
    const sx = notlar.map((_, i) => px[i] === px[i] ? [px[i], px[i]] : [yariCap[i] + 4, DW - yariCap[i] - 4]);
    const sy = notlar.map((_, i) => py[i] === py[i] ? [py[i], py[i]] : [yariCap[i] + 4, DH - yariCap[i] - 4]);
    {
      const _gruplar = new Map();
      for (let i = 0; i < notlar.length; i++) {
        if (px[i] === px[i] && py[i] === py[i]) {
          const _k = `${notlar[i].puan.hiz},${notlar[i].puan.basari}`;
          let _g = _gruplar.get(_k);
          if (!_g) { _g = []; _gruplar.set(_k, _g); }
          _g.push(i);
        }
      }

      for (const _g of _gruplar.values()) {
        const _len = _g.length;
        if (_len < 2) continue;
        for (let _m = 0; _m < _len; _m++) {
          const _idx = _g[_m];
          const _yar = 0.37 * Math.sqrt((_m + 0.5) / _len);
          const _aci = _m * ALTIN;
          const _tx = px[_idx] + _yar * Math.cos(_aci) * ux;
          const _ty = py[_idx] - _yar * Math.sin(_aci) * uy;
          sx[_idx] = [_tx, _tx];
          sy[_idx] = [_ty, _ty];
        }
      }
    }
    const kis = (i) => {
      X[i] = sx[i][0] === sx[i][1] ? sx[i][0] : Math.max(sx[i][0], Math.min(sx[i][1], X[i]));
      Y[i] = sy[i][0] === sy[i][1] ? sy[i][0] : Math.max(sy[i][0], Math.min(sy[i][1], Y[i]));
    };
    const bos = (i) => px[i] !== px[i] && py[i] !== py[i];
    for (let i = 0; i < N; i++) {
      const r = 0.3 * boy * Math.sqrt((i + 0.5) / N), a = i * ALTIN;
      X[i] = px[i] === px[i] ? px[i] : OX + r * Math.cos(a);
      Y[i] = py[i] === py[i] ? py[i] : OY + r * Math.sin(a);
      kis(i);
    }
    const ana = [];
    for (let i = 0; i < N; i++) if (N <= 300 || komsular[i].size > 6) ana.push(i);
    const adYeri = (guc) => {
      for (const i of ana) {
        const en = (enler[i] * 5.5 + 4) * px1, yb = 7.5 * px1, cy = Y[i] + yariCap[i] + 3 * px1 + yb;
        for (let j = 0; j < N; j++) {
          const dx = X[j] - X[i], dy = Y[j] - cy, gx = en + yariCap[j] - Math.abs(dx), gy = yb + yariCap[j] - Math.abs(dy);
          if (j === i || gx <= 0 || gy <= 0) continue;
          if (gx < gy * 2) hx[j] += (dx < 0 ? -gx : gx) * guc;
          else hy[j] += (dy < 0 ? -gy : gy) * guc;
        }
      }
    };
    const ADIM = Math.max(90, Math.min(400, Math.round(9e7 / (N * N + 1)))), L = 95, ITME = 3200, UZAK = 340 * 340, bosOran = notlar.reduce((a, _, i) => a + bos(i), 0) / N, CEK = 0.05 * (1 - bosOran) ** 2 + 4e-3;
    for (let t = 0; t < ADIM; t++) {
      const isi = 1 - 0.9 * t / ADIM;
      hx.fill(0);
      hy.fill(0);
      for (let i = 0; i < N; i++) for (let j = i + 1; j < N; j++) {
        let dx = X[j] - X[i], dy = Y[j] - Y[i], d2 = dx * dx + dy * dy;
        if (d2 > UZAK) continue;
        if (d2 < 0.01) {
          dx = 0.1;
          d2 = 0.01;
        }
        const d = Math.sqrt(d2), dar = yariCap[i] + yariCap[j] + ARA;
        const f = Math.min(14, (bos(i) && bos(j) ? ITME * (1 + 2 * bosOran) : ITME) / (d2 + 60)) + (d < dar ? (dar - d) * 0.45 / isi : 0), ex2 = dx / d * f, ey2 = dy / d * f;
        hx[i] -= ex2;
        hy[i] -= ey2;
        hx[j] += ex2;
        hy[j] += ey2;
      }
      for (const c of cizgiler) {
        const dx = X[c.b] - X[c.a], dy = Y[c.b] - Y[c.a], d = Math.hypot(dx, dy) || 1;
        const f = (d - L) * 0.16 / Math.sqrt(Math.min(komsular[c.a].size, komsular[c.b].size)) * (bos(c.a) !== bos(c.b) ? 0.15 : 1) * (kume[c.a] === kume[c.b] ? 1 : 0.12);
        const pa = komsular[c.b].size / (komsular[c.a].size + komsular[c.b].size);
        hx[c.a] += dx / d * f * pa;
        hy[c.a] += dy / d * f * pa;
        hx[c.b] -= dx / d * f * (1 - pa);
        hy[c.b] -= dy / d * f * (1 - pa);
      }
      const ayir = 0.12 * bosOran ** 4;
      const orta = kumeler.map((u) => {
        let x = 0, y = 0;
        for (const i of u) {
          x += X[i];
          y += Y[i];
        }
        return [x / u.length, y / u.length, 40 * Math.sqrt(u.length) + 45];
      });
      kumeler.forEach((u, g) => {
        let gx = 0, gy = 0;
        orta.forEach(([x, y, r], o) => {
          if (o === g) return;
          const dx = orta[g][0] - x || 0.1, dy = orta[g][1] - y, uz = Math.hypot(dx, dy), dar = r + orta[g][2];
          if (uz < dar) {
            gx += dx / uz * (dar - uz) * ayir;
            gy += dy / uz * (dar - uz) * ayir;
          }
        });
        for (const i of u) if (bos(i)) {
          hx[i] += gx + (orta[g][0] - X[i]) * 0.03;
          hy[i] += gy + (orta[g][1] - Y[i]) * 0.03;
        }
      });
      if (t > ADIM * 0.7) adYeri(0.5);
      for (let i = 0; i < N; i++) {
        hx[i] += px[i] === px[i] ? (px[i] - X[i]) * 0.12 : (OX - X[i]) * CEK;
        hy[i] += py[i] === py[i] ? (py[i] - Y[i]) * 0.12 : (OY - Y[i]) * CEK;
        const h = Math.hypot(hx[i], hy[i]), s = isi * Math.min(1, 30 / (h || 1));
        X[i] += hx[i] * s;
        Y[i] += hy[i] * s;
        kis(i);
      }
    }
    for (let t = 0; t < (N > 400 ? 20 : 150); t++) {
      hx.fill(0);
      hy.fill(0);
      for (let i = 0; i < N; i++) for (let j = i + 1; j < N; j++) {
        const dar = yariCap[i] + yariCap[j] + ARA * 0.7, dx = X[j] - X[i], dy = Y[j] - Y[i];
        if (Math.abs(dx) >= dar || Math.abs(dy) >= dar) continue;
        const d = Math.hypot(dx, dy) || 0.1;
        if (d >= dar) continue;
        const f = (dar - d) * 0.35, ex2 = (dx || 0.1) / d * f, ey2 = dy / d * f;
        hx[i] -= ex2;
        hy[i] -= ey2;
        hx[j] += ex2;
        hy[j] += ey2;
      }
      adYeri(0.3);
      for (let i = 0; i < N; i++) {
        X[i] += hx[i];
        Y[i] += hy[i];
        kis(i);
      }
    }
    if (N > 1 && bosOran === 1) {
      const a = Math.min(...X), b = Math.max(...X), c = Math.min(...Y), e = Math.max(...Y);
      let gx = DW * 0.94 / (b - a || 1), gy = DH * 0.94 / (e - c || 1);
      gx = Math.min(gx, gy * 1.35);
      gy = Math.min(gy, gx * 1.35);
      for (let i = 0; i < N; i++) {
        X[i] = OX + (X[i] - (a + b) / 2) * gx;
        Y[i] = OY + (Y[i] - (c + e) / 2) * gy;
      }
    }
    for (let i = 0; i < N; i++) {
      X[i] -= OX;
      Y[i] -= OY;
    }
  };
  const svg = svgEl("svg"), gBag = svgEl("g"), gNokta = svgEl("g"), gEtiket = svgEl("g");
  const izgara = svgEl("path", { class: "izgara" }), eksen = svgEl("path", { class: "eksen" });
  gBag.setAttribute("stroke-width", 0.8);
  svg.append(izgara, eksen, gBag, gNokta, gEtiket);
  alan.append(svg);
  const uc = (text, anchor) => {
    const el = svgEl("text", { class: "uc", "text-anchor": anchor });
    el.textContent = text;
    svg.append(el);
    return el;
  };
  const ucSol = uc("← Speed", "start");
  const ucSag = uc("Speed →", "end");
  const ucUst = uc("↑ Success", "middle");
  const ucAlt = uc("↓ Success", "middle");
  const notYollari = notlar.map(() => []), daireler = [], etiketler = [];
  for (const c of cizgiler) {
    c.el = svgEl("line", { class: c.tur === "≠" ? "bag zit" : c.tur === "≈" ? "bag partial" :
      c.tur === "-" ? (kume[c.a] !== kume[c.b] ? "bag plain uzak" : "bag plain") : "bag" });
    notYollari[c.a].push(c.el);
    notYollari[c.b].push(c.el);
    gBag.append(c.el);
  }
  notlar.forEach((n, i) => {
    const label = n.ad + ", " + puanSatiri(n) + ", " + LINK_LABELS[n.relation];
    const c = svgEl("circle", { class: "nokta " + n.rating + " " + n.relation, "data-i": i, tabindex: 0, role: "button", "aria-label": label });
    const title = svgEl("title"); title.textContent = label; c.append(title);
    if (kume[i] >= 0) c.style.setProperty("--renk", `var(--color-${RENKLER[kume[i] % RENKLER.length]})`);
    const t = svgEl("text", { class: "etiket" });
    t.textContent = etiketMetin[i];
    daireler.push(c);
    etiketler.push(t);
    gNokta.append(c);
    gEtiket.append(t);
  });
  let k = 1, tx = 0, ty = 0, hk = 1, htx = 0, hty = 0, k0 = 1, raf = 0, sonKare = 0, secili = -1, ustunde = -1, elle = false, tutulan = -1, canli = false, tutX = 0, tutY = 0;
  const sakin = matchMedia("(prefers-reduced-motion: reduce)").matches;
  const PX = new Float64Array(N), PY = new Float64Array(N), VX = new Float64Array(N), VY = new Float64Array(N), adOp = new Float64Array(N);
  const fizik = () => {
    const fx = new Float64Array(N), fy = new Float64Array(N);
    for (let i = 0; i < N; i++) {
      fx[i] = (X[i] - PX[i]) * 0.045;
      fy[i] = (Y[i] - PY[i]) * 0.045;
    }
    for (const { a, b } of cizgiler) {
      const dx = (PX[a] - X[a] - PX[b] + X[b]) * 0.01, dy = (PY[a] - Y[a] - PY[b] + Y[b]) * 0.01, ga = Math.min(1, 5 / komsular[a].size), gb = Math.min(1, 5 / komsular[b].size);
      fx[a] -= dx * ga;
      fy[a] -= dy * ga;
      fx[b] += dx * gb;
      fy[b] += dy * gb;
    }
    if (N <= 400) for (let i = 0; i < N; i++) for (let j = i + 1; j < N; j++) {
      const dx = PX[j] - PX[i], dy = PY[j] - PY[i], dar = (yariCap[i] + yariCap[j]) * 1.15;
      if (Math.abs(dx) >= dar || Math.abs(dy) >= dar) continue;
      const u = Math.hypot(dx, dy) || 1;
      const spacing = Math.min(dar, Math.hypot(X[j]-X[i], Y[j]-Y[i]));
      if (u < spacing) {
        const f = (spacing - u) * 0.12, a = dx / u * f, b = dy / u * f;
        fx[i] -= a;
        fy[i] -= b;
        fx[j] += a;
        fy[j] += b;
      }
    }
    let hiz = 0;
    for (let i = 0; i < N; i++) {
      if (i === tutulan) {
        PX[i] = tutX;
        PY[i] = tutY;
        VX[i] = VY[i] = 0;
        continue;
      }
      VX[i] = (VX[i] + fx[i]) * 0.68;
      VY[i] = (VY[i] + fy[i]) * 0.68;
      PX[i] += VX[i];
      PY[i] += VY[i];
      hiz = Math.max(hiz, Math.abs(VX[i]), Math.abs(VY[i]), Math.abs(fx[i]) * 3, Math.abs(fy[i]) * 3);
    }
    if (tutulan < 0 && hiz * k < 0.02) {
      PX.set(X);
      PY.set(Y);
      VX.fill(0);
      VY.fill(0);
      canli = false;
    }
  };
  const ex = (i) => PX[i] * k + tx, ey = (i) => PY[i] * k + ty;
  const kirp = (x1, y1, x2, y2, W, H) => {
    let a = 0, b = 1;
    const dx = x2 - x1, dy = y2 - y1;
    for (const [p, q] of [[-dx, x1 + 9], [dx, W + 9 - x1], [-dy, y1 + 9], [dy, H + 9 - y1]]) {
      if (p === 0) {
        if (q < 0) return null;
        continue;
      }
      const r = q / p;
      if (p < 0) a = Math.max(a, r);
      else b = Math.min(b, r);
      if (a > b) return null;
    }
    return [x1 + a * dx, y1 + a * dy, x1 + b * dx, y1 + b * dy];
  };
  const kare = (t) => {
    raf = 0;
    const dt = sik(t - sonKare, 4, 40);
    sonKare = t;
    const c = sakin ? 1 : 1 - Math.exp(-dt / 100), yakin = Math.abs(hk / k - 1) < 1e-4 && Math.hypot(htx - tx, hty - ty) < 0.05;
    if (yakin) {
      k = hk;
      tx = htx;
      ty = hty;
    } else {
      k += (hk - k) * c;
      tx += (htx - tx) * c;
      ty += (hty - ty) * c;
    }
    if (canli) for (let n = Math.max(1, Math.round(dt / 16.7)); n-- && canli; ) fizik();
    const ad = ciz(sakin ? 1 : 1 - Math.exp(-dt / 90));
    if (!yakin || canli || ad) planla();
  };
  const ciz = (ac2) => {
    const W = alan.clientWidth, H = alan.clientHeight, z = k / k0;
    if (!W || !H) return;
    const ox = sik(tx, -9, W + 9), oy = sik(ty, -9, H + 9), ks = (v) => Math.round(v) + 0.5;
    const on = 10 ** Math.floor(Math.log10(90 / (ux * k))), p = ux * k * on * [1, 2, 5, 10].find((a) => ux * k * on * a >= 90 - 1e-6);
    let yolu = "";
    for (let i = Math.ceil(-tx / p); i * p + tx <= W; i++) if (i) yolu += `M${ks(i * p + tx)} 0V${H}`;
    for (let i = Math.ceil(-ty / p); i * p + ty <= H; i++) if (i) yolu += `M0 ${ks(i * p + ty)}H${W}`;
    izgara.setAttribute("d", yolu);
    eksen.setAttribute("d", `M${ks(ox)} 0V${H}M0 ${ks(oy)}H${W}`);
    const opX = sik(1 - Math.max(0, -ty, ty - H) / 48, 0, 1);
    const opY = sik(1 - Math.max(0, -tx, tx - W) / 48, 0, 1);
    const ay = sik(oy - 8, 22, H - 14), ax = sik(ox, 44, W - 44);
    const setUc = (el, x, y, op) => {
      el.style.display = op > 0.01 ? "" : "none";
      if (op > 0.01) {
        el.style.opacity = op.toFixed(2);
        el.setAttribute("x", x);
        el.setAttribute("y", y);
      }
    };
    setUc(ucSol, 12, ay.toFixed(1), opX);
    setUc(ucSag, W - 12, ay.toFixed(1), opX);
    setUc(ucUst, ax.toFixed(1), 20, opY);
    setUc(ucAlt, ax.toFixed(1), H - 12, opY);
    for (const c of cizgiler) {
      const p = kirp(ex(c.a), ey(c.a), ex(c.b), ey(c.b), W, H);
      c.el.style.display = p ? "" : "none";
      if (p) ["x1", "y1", "x2", "y2"].forEach((a, n) => c.el.setAttribute(a, p[n].toFixed(1)));
    }
    const buyu = sik(Math.sqrt(z), 0.3, 1) * panel(), R = (i) => r0[i] * buyu, gor = [], kutu = [];
    for (let i = 0; i < N; i++) {
      const x = ex(i), y = ey(i), r = R(i), v = x > -20 && x < W + 20 && y > -20 && y < H + 20;
      daireler[i].style.display = v ? "" : "none";
      if (!v) continue;
      daireler[i].setAttribute("cx", x.toFixed(1));
      daireler[i].setAttribute("cy", y.toFixed(1));
      daireler[i].setAttribute("r", r.toFixed(2));
      gor.push(i);
      kutu.push([x - r - 1, y - r - 1, x + r + 1, y + r + 1, i]);
    }
    const punto = sik(10.5 + 1.2 * Math.log(z), 10, 13.5), gs = new Set(gor), cakis = (a) => kutu.some((b) => b[4] !== a[4] && a[0] < b[2] && a[2] > b[0] && a[1] < b[3] && a[3] > b[1]);
    svg.style.setProperty("--punto", punto + "px");
    const acikAna = sik((z - 0.85) / 0.35, 0, 1), acikDiger = sik((z - 1.15) / 0.35, 0, 1), one = [ustunde, secili].filter((i) => i >= 0);
    const yakin = new Set(secili >= 0 ? komsular[secili].keys() : []);
    let degisen = false;
    for (const i of etiketSirasi) {
      const el = etiketler[i], odak = one.includes(i), dogal = yakin.has(i) ? 0.9 : komsular[i].size > 6 ? acikAna : acikDiger, sf = odak ? 1 : dogal;
      let a = null;
      if (sf > 0 && gs.has(i)) {
        const en = enler[i] * punto / 2 + 1, x = ex(i), y = ey(i) + R(i) + 3;
        a = [x - en, y, x + en, y + punto * 1.15, i];
        if (dogal > 0 && a[0] > 2 && a[2] < W - 2 && a[3] < H - 2 && !cakis(a)) kutu.push(a);
        else if (!odak) a = null;
      }
      const h = a ? sf : 0;
      if (Math.abs(h - adOp[i]) < 0.02) adOp[i] = h;
      else {
        const step = h < adOp[i] ? Math.min(1, ac2 * 2.2) : ac2;
        adOp[i] += (h - adOp[i]) * step;
        degisen = true;
      }
      el.classList.toggle("acik", !!a);
      el.classList.toggle("odak", odak);
      const visible = adOp[i] > 0.01 && gs.has(i);
      el.style.display = visible ? "" : "none";
      el.setAttribute("fill-opacity", adOp[i].toFixed(2));
      if (visible) {
        el.setAttribute("x", ex(i).toFixed(1));
        el.setAttribute("y", (ey(i) + R(i) + 3 + punto * 0.85).toFixed(1));
      }
    }
    const ust = one[0] >= 0 ? etiketler[one[0]] : null;
    if (ust && gEtiket.lastChild !== ust) gEtiket.append(ust);
    return degisen;
  };
  const planla = () => {
    if (!raf) raf = requestAnimationFrame(kare);
  };
  const kenar = (W, H) => Math.max(26, Math.min(W, H) * 0.06);
  const basaDon = () => {
    const W = alan.clientWidth, H = alan.clientHeight, m = kenar(W, H);
    const width = Math.max(1, W - 2 * m), height = Math.max(1, H - 2 * m);
    k0 = Math.min(width / DW, height / DH);
    const left = Math.min(...X), right = Math.max(...X), top = Math.min(...Y), bottom = Math.max(...Y);
    hk = N < 2 ? k0 : Math.min(5 * k0, width / (right - left || 1), height / (bottom - top || 1));
    htx = W / 2 - hk * (left + right) / 2;
    hty = H / 2 - hk * (top + bottom) / 2;
    elle = false;
    planla();
  };
  const kur = (ilk) => {
    const W = alan.clientWidth, H = alan.clientHeight;
    if (!W || !H) return;
    yerles(W, H, kenar(W, H));
    basaDon();
    if (ilk) {
      k = hk;
      tx = htx;
      ty = hty;
    }
    if (sakin) {
      PX.set(X);
      PY.set(Y);
    } else canli = true;
  };
  const yakinlas = (c, mx, my) => {
    const y = sik(hk * c, k0 * 1e-6, k0 * 1e9);
    htx = mx - (mx - htx) * y / hk;
    hty = my - (my - hty) * y / hk;
    hk = y;
    elle = true;
    planla();
  };
  let eskiW = 0, eskiH = 0, bekle = 0;
  const gozcu = new ResizeObserver(() => {
    const W = alan.clientWidth, H = alan.clientHeight;
    if (!W || !H || W === eskiW && H === eskiH) return;
    if (!eskiW) kur(true);
    else {
      const a = (W - eskiW) / 2, b = (H - eskiH) / 2;
      tx += a;
      htx += a;
      ty += b;
      hty += b;
      planla();
      clearTimeout(bekle);
      if (!elle) bekle = setTimeout(kur, 150);
    }
    eskiW = W;
    eskiH = H;
  });
  gozcu.observe(alan);
  let parlayan = [];
  const parlat = () => {
    for (const el of parlayan) el.classList.remove("parla");
    parlayan = secili < 0 ? [] : notYollari[secili];
    for (const el of parlayan) el.classList.add("parla");
    planla();
  };
  const uzerinde = (i) => {
    if (i === ustunde) return;
    ustunde = i;
    alan.style.cursor = i >= 0 ? "pointer" : "";
    planla();
  };
  const isaretle = (i) => {
    if (secili >= 0) daireler[secili].classList.remove("secili");
    secili = i;
    if (i >= 0) daireler[i].classList.add("secili");
    parlat();
  };
  const sec = (i) => {
    isaretle(i);
    notAc(notlar[i].ad);
  };
  const yerel = (e) => {
    const r = alan.getBoundingClientRect();
    return [e.clientX - r.left, e.clientY - r.top];
  };
  const enYakin = (e) => {
    const [mx, my] = yerel(e), b = sik(Math.sqrt(k / k0), 0.3, 1) * panel();
    let en = -1, ed2 = e.pointerType === "touch" ? 16 : 7;
    for (let i = 0; i < N; i++) {
      const u = Math.hypot(ex(i) - mx, ey(i) - my) - r0[i] * b;
      if (u < ed2) {
        ed2 = u;
        en = i;
      }
    }
    return en;
  };
  alan.addEventListener("wheel", (e) => {
    e.preventDefault();
    const d = e.deltaY * (e.deltaMode ? 30 : 1);
    yakinlas(Math.exp(-sik(d * (e.ctrlKey ? 0.012 : 34e-4), -0.5, 0.5)), ...yerel(e));
  }, { passive: false });
  let jest = 1;
  for (const ad of ["gesturestart", "gesturechange", "gestureend"]) alan.addEventListener(ad, (e) => {
    e.preventDefault();
    if (ad === "gesturechange") yakinlas(e.scale / jest, ...yerel(e));
    jest = ad === "gesturechange" ? e.scale : 1;
  });
  const parmak = /* @__PURE__ */ new Map();
  let surdu = false, bas = [0, 0], sonDokun = 0, aday = -1, ivX = 0, ivY = 0, sonOynat = 0;
  const olay = (ad, f) => alan.addEventListener(ad, f);
  olay("pointerdown", (e) => {
    if (e.button > 0) return;
    parmak.set(e.pointerId, yerel(e));
    if (parmak.size === 1) {
      surdu = false;
      bas = yerel(e);
      aday = enYakin(e);
      ivX = ivY = 0;
      hk = k;
      htx = tx;
      hty = ty;
    } else {
      surdu = true;
      tutulan = -1;
    }
  });
  olay("pointermove", (e) => {
    const o = parmak.get(e.pointerId);
    if (!o) {
      if (e.pointerType !== "touch") uzerinde(enYakin(e));
      return;
    }
    const p = yerel(e), once = [...parmak.values()].map((q) => [...q]);
    parmak.set(e.pointerId, p);
    if (parmak.size === 1) {
      if (!surdu && Math.hypot(p[0] - bas[0], p[1] - bas[1]) > 5) {
        surdu = true;
        alan.classList.add("surukle");
        try {
          alan.setPointerCapture(e.pointerId);
        } catch (_) {
        }
      }
      if (surdu && aday >= 0) {
        tutulan = aday;
        tutX = (p[0] - tx) / k;
        tutY = (p[1] - ty) / k;
        canli = true;
        if (ustunde !== aday) uzerinde(aday);
        planla();
      } else if (surdu) {
        const a = p[0] - o[0], b = p[1] - o[1], dt = Math.max(1, e.timeStamp - sonOynat);
        sonOynat = e.timeStamp;
        ivX = ivX * 0.6 + a / dt * 0.4;
        ivY = ivY * 0.6 + b / dt * 0.4;
        tx += a;
        htx += a;
        ty += b;
        hty += b;
        elle = true;
        planla();
      }
    } else if (parmak.size === 2) {
      const [a, b] = [...parmak.values()], [c, d] = once, u = (p2, q) => Math.hypot(p2[0] - q[0], p2[1] - q[1]) || 1;
      htx += (p[0] - o[0]) / 2;
      hty += (p[1] - o[1]) / 2;
      yakinlas(u(a, b) / u(c, d), (a[0] + b[0]) / 2, (a[1] + b[1]) / 2);
    }
  });
  const birak = (e) => {
    const vardi = parmak.delete(e.pointerId);
    alan.classList.remove("surukle");
    if (tutulan >= 0) {
      tutulan = -1;
      if (e.pointerType === "touch") uzerinde(-1);
      planla();
    } else if (vardi && surdu && !parmak.size && !sakin && e.timeStamp - sonOynat < 60) {
      htx += ivX * 130;
      hty += ivY * 130;
      planla();
    }
    if (!vardi || surdu || e.type !== "pointerup") return;
    const i = enYakin(e);
    if (i >= 0) return sec(i);
    if (secili >= 0) isaretle(-1);
    if (e.pointerType === "touch") {
      if (Date.now() - sonDokun < 300) basaDon();
      sonDokun = Date.now();
    }
  };
  olay("pointerup", birak);
  olay("pointercancel", birak);
  alan.addEventListener("pointerleave", () => {
    if (tutulan < 0) uzerinde(-1);
  });
  olay("dblclick", (e) => {
    if (enYakin(e) < 0) basaDon();
  });
  svg.addEventListener("focusin", (e) => {
    if (e.target.matches(":focus-visible")) uzerinde(+e.target.dataset.i);
  });
  svg.addEventListener("focusout", () => uzerinde(-1));
  alan.addEventListener("keydown", (e) => {
    const h = e.target.dataset && e.target.dataset.i, W = alan.clientWidth / 2, H = alan.clientHeight / 2;
    const index = h != null ? +h : ustunde >= 0 ? ustunde : secili;
    if (notlar[index] && infoKey(e)) return info(notlar[index].ad);
    if (e.metaKey || e.ctrlKey) return;
    if (e.key === "Escape") {
      if (secili >= 0) isaretle(-1);
    } else if (e.key === "+" || e.key === "=") yakinlas(1.3, W, H);
    else if (e.key === "-") yakinlas(1 / 1.3, W, H);
    else if (e.key === "0") basaDon();
    else if (h != null && (e.key === "Enter" || e.key === " ")) {
      e.preventDefault();
      sec(+h);
    }
  });
  return () => {
    gozcu.disconnect();
    clearTimeout(bekle);
    cancelAnimationFrame(raf);
    raf = -1;
  };
}
// Bağın gösterdiği not: önce tam ad, sonra son parçası aynı olan not, o da yoksa son parça.
function bagHedefi(adlar, yol) {
  const tam = yol.split(/[#|]/)[0].trim().replace(/\.md$/, ""), son = tam.split("/").pop();
  if (adlar.includes(tam)) return tam;
  return adlar.includes(son) ? son : adlar.find((a) => a.split("/").pop() === son) ?? son;
}
function infoKey(e) {
  if (!e.ctrlKey || e.altKey || e.metaKey || e.shiftKey || e.code !== "KeyI") return false;
  e.preventDefault();
  e.stopPropagation();
  return true;
}
var TUR = { play: "dugerior-play", harita: "dugerior-harita", not: "dugerior-not", bulgu: "dugerior-bulgu", liste: "dugerior-liste", alan: "dugerior-alan" };
var Sekme = class extends ItemView {
  constructor(leaf, eklenti) {
    super(leaf);
    this.eklenti = eklenti;
    this.navigation = true;
    this.tur = 0;
  }
  getIcon() {
    return "brain-circuit";
  }
  // İçeriği hazırlar. Yeni istek gelirse eskisinin sonucu atılır; eldeki içerik yenisi gelene kadar durur.
  async doldur(hazirla) {
    const tur = ++this.tur, kutu = this.contentEl;
    if (!this.dolu) {
      kutu.empty();
      kutu.createDiv({ cls: "dugerior-bekle", text: this.eklenti.ayar.kaynak !== "klasor" ? "Reading from ESP32…" : "Reading…" });
    }
    try {
      const goster = await hazirla();
      if (tur !== this.tur) return;
      kutu.empty();
      this.dolu = true;
      await goster(kutu);
    } catch (e) {
      if (tur !== this.tur) return;
      if (this.dolu) {
        new Notice(`Refresh failed. Showing the previous result. ${e.message}`);
        return;
      }
      kutu.empty();
      const h = kutu.createDiv({ cls: "dugerior-bekle" });
      h.createEl("p", { text: e.message });
      h.createEl("button", { text: "Try again" }).onclick = () => this.yenile(true);
    }
  }
  baglanti(ust, ad) {
    const a = ust.createEl("a", { cls: "internal-link", text: ad, href: "#" });
    a.onclick = (e) => {
      e.preventDefault();
      e.stopPropagation();
      this.eklenti.notAc(ad, this.leaf);
    };
  }
  // "a ≠ b" ve altında dayanağı
  bulgu(ust, b, aciklama) {
    const s = ust.createDiv({ cls: "dugerior-bulgu" }), c = s.createDiv();
    this.baglanti(c, b.a);
    c.createSpan({ cls: b.isaret === "≠" ? "dugerior-isaret zit" : "dugerior-isaret", text: ` ${b.isaret} ` });
    this.baglanti(c, b.b);
    if (b.kanit) s.createDiv({ cls: "dugerior-kanit", text: `${aciklama}: ${b.kanit}` });
  }
};
class PlaygroundView extends Sekme {
  getViewType() { return TUR.play; }
  getDisplayText() { return "Playground"; }
  getIcon() { return "box"; }
  yenile() {} // Memory refresh must preserve the current simulation.
  onClose() { this.child?.kill(); this.observer?.disconnect(); }
  onOpen() {
    const root = this.contentEl;
    root.empty();
    root.addClass("dg-play");
    const stage = root.createDiv({ cls: "dg-stage" });
    const canvas = stage.createEl("canvas", { attr: { "aria-label": "Experiment viewport" } });
    const readout = stage.createDiv({ cls: "dg-readout" });
    const links = stage.createDiv({ cls: "dg-links" });
    const terminal = root.createDiv({ cls: "dg-terminal" });
    const log = terminal.createEl("pre", { attr: { "aria-live": "polite" } });
    const line = terminal.createDiv();
    line.createSpan({ text: "lua ›" });
    const input = line.createEl("textarea", { attr: { rows: "1", placeholder: "return braking(4, 2, 1024)", "aria-label": "Lua job", spellcheck: "false", maxlength: "16384" } });
    const resizeInput = () => {
      if (!input.style) return;
      input.style.height = "auto";
      let lh = 18;
      try { lh = parseFloat(getComputedStyle(input).lineHeight) || 18; } catch {}
      const maxH = lh * 8;
      const h = input.scrollHeight || lh;
      input.style.height = Math.min(h, maxH) + "px";
      input.style.overflowY = h > maxH ? "auto" : "hidden";
    };
    input.oninput = resizeInput;
    let angle = -.48, pitch = Math.asin(.56), zoom = 1, panX = 0, panY = 0, last, result, drag;
    const pointers = new Map();
    const draw = () => {
      const w = stage.clientWidth, h = stage.clientHeight, d = Math.min(window.devicePixelRatio || 1, 2);
      if (!w || !h) return;
      canvas.width = w*d; canvas.height = h*d;
      const c = canvas.getContext("2d");
      c.scale(d,d);
      c.translate(w/2,h/2);
      const scale = Math.min(w,h*1.5)*zoom/13, a = Math.cos(angle), b = Math.sin(angle), sp = Math.sin(pitch), cp = Math.cos(pitch);
      const xy = (x,y,z=0) => [panX+scale*(x*a-y*b),panY+scale*(sp*(x*b+y*a)-cp*z)];
      const stroke = (x,y,u,v,color,width=1) => {
        c.beginPath(); c.strokeStyle = color; c.lineWidth = width;
        c.moveTo(...xy(x,y,0)); c.lineTo(...xy(u,v,0)); c.stroke();
      };
      const asp = Math.abs(sp), gridFade = Math.max(0, Math.min(1, (asp - 0.04) / 0.24));
      const originInk = "rgba(136,155,173,0.22)";
      if (gridFade > 0.01) {
        const step = (asp < 0.18 || scale * asp < 6) ? 5 : 1;
        const minorInk = `rgba(136,155,173,${(0.10 * gridFade).toFixed(3)})`;
        const majorInk = `rgba(136,155,173,${(0.22 * gridFade).toFixed(3)})`;
        for (let i = -80; i <= 80; i += step) {
          const ink = i === 0 ? originInk : (i % 5 ? minorInk : majorInk);
          stroke(i, -80, i, 80, ink); stroke(-80, i, 80, i, ink);
        }
      } else {
        stroke(0, -80, 0, 80, originInk); stroke(-80, 0, 80, 0, originInk);
      }
      const compass = () => {
        c.save();
        c.translate(w / 2 - 28, -h / 2 + 28);
        const r = 15;
        c.beginPath(); c.arc(0, 0, r + 6, 0, Math.PI * 2);
        c.fillStyle = 'rgba(128,136,148,0.08)';
        c.strokeStyle = 'rgba(128,136,148,0.24)';
        c.lineWidth = 1;
        c.fill(); c.stroke();
        const axes = [[a, sp * b, cp * b, '#c97a76'], [-b, sp * a, cp * a, '#7eb08a'], [0, -cp, sp, '#7a9ec2']].sort((u, v) => u[2] - v[2]);
        c.lineWidth = 1.5; c.lineCap = 'round';
        for (const [gx, gy, dz, col] of axes) {
          const px = gx * r, py = gy * r, l = Math.hypot(px, py);
          c.globalAlpha = dz < 0 ? 0.52 : 0.92; c.strokeStyle = c.fillStyle = col;
          if (l > 0.5) {
            const ux = px / l, uy = py / l, ah = Math.min(5, l), aw = ah * 0.46;
            if (l > 3) {
              c.beginPath(); c.moveTo(0, 0); c.lineTo(px - ux * 3, py - uy * 3); c.stroke();
            }
            c.beginPath(); c.moveTo(px, py); c.lineTo(px - ux * ah - uy * aw, py - uy * ah + ux * aw); c.lineTo(px - ux * ah + uy * aw, py - uy * ah - ux * aw); c.closePath(); c.fill();
          } else {
            c.beginPath(); c.arc(px, py, 2, 0, Math.PI * 2); c.fill();
          }
        }
        c.globalAlpha = 0.7; c.fillStyle = '#9aa3b0'; c.beginPath(); c.arc(0, 0, 1.6, 0, Math.PI * 2); c.fill();
        c.restore();
      };
      if (!result) return compass();
      if (result.experiment === "scene" && (Array.isArray(result.curves) || Array.isArray(result.points) || Array.isArray(result.rings))) {
        const curves = Array.isArray(result.curves) ? result.curves.filter(cv => cv && Array.isArray(cv.pts) && cv.pts.length) : [];
        const points = Array.isArray(result.points) ? result.points.filter(Boolean) : [];
        const rings = Array.isArray(result.rings) ? result.rings.filter(rg => rg && Number.isFinite(rg.r) && rg.r > 0) : [];
        const pt3 = p => Array.isArray(p) ? [p[0] || 0, p[1] || 0, p[2] || 0] : [p?.x || 0, p?.y || 0, p?.z || 0];
        let maxR = 1.0;
        const bump = (x, y, z) => {
          for (const v of [x, y, z]) if (Number.isFinite(v) && Math.abs(v) > maxR) maxR = Math.abs(v);
        };
        for (const cv of curves) for (const p of cv.pts) bump(...pt3(p));
        for (const p of points) bump(...pt3(p));
        for (const rg of rings) bump(rg.r, rg.r, rg.z || 0);
        const s = 4.5 / maxR;
        const safeCol = (col, fb) => typeof col === "string" && /^#[0-9a-f]{3,8}$/i.test(col) ? col : fb;
        for (const rg of rings) {
          const r = rg.r * s, z = (rg.z || 0) * s;
          c.beginPath();
          c.strokeStyle = safeCol(rg.color, "#889bad");
          c.lineWidth = 1.2;
          for (let k = 0; k <= 48; k++) {
            const th = (k / 48) * Math.PI * 2;
            const [rx, ry] = xy(r * Math.cos(th), r * Math.sin(th), z);
            if (k === 0) c.moveTo(rx, ry); else c.lineTo(rx, ry);
          }
          c.stroke();
        }
        for (const cv of curves) {
          const col = safeCol(cv.color, "#57dec4");
          const w = Number.isFinite(cv.width) ? Math.max(0.5, Math.min(4, cv.width)) : 1.5;
          c.beginPath(); c.strokeStyle = col.length === 7 ? col + "28" : "rgba(87,222,196,0.16)"; c.lineWidth = 1;
          cv.pts.forEach((p, j) => {
            const [px, py] = pt3(p);
            const [sx, sy] = xy(px * s, py * s, 0);
            if (j === 0) c.moveTo(sx, sy); else c.lineTo(sx, sy);
          });
          c.stroke();
          c.beginPath(); c.strokeStyle = col; c.lineWidth = w;
          cv.pts.forEach((p, j) => {
            const [px, py, pz] = pt3(p);
            const [sx, sy] = xy(px * s, py * s, pz * s);
            if (j === 0) c.moveTo(sx, sy); else c.lineTo(sx, sy);
          });
          c.stroke();
        }
        for (const p of points) {
          const [px, py, pz] = pt3(p);
          const col = safeCol(p.color, "#57dec4");
          const r = Number.isFinite(p.r) ? Math.max(1, Math.min(12, p.r)) : 3.5;
          const [sx, sy] = xy(px * s, py * s, pz * s);
          c.beginPath(); c.arc(sx, sy, r, 0, 2 * Math.PI); c.fillStyle = col; c.fill();
        }
        return compass();
      }
      if (result.experiment === "orbit" && Array.isArray(result.orbits)) {
        const orbits = result.orbits.filter(o => o && Array.isArray(o.pts) && o.pts.length);
        if (orbits.length) {
          let maxR = 1.6;
          for (const o of orbits) {
            for (const p of o.pts) {
              const r = Math.min(4.0, Math.hypot(p[0] || 0, p[1] || 0, p[2] || 0));
              if (r > maxR) maxR = r;
            }
          }
          const s = 4.6 / maxR;
          const crashR = 0.35 * s;
          c.beginPath();
          c.strokeStyle = "rgba(255,107,122,0.38)";
          c.lineWidth = 1.2;
          for (let k = 0; k <= 36; k++) {
            const th = (k / 36) * Math.PI * 2;
            const [rx, ry] = xy(crashR * Math.cos(th), crashR * Math.sin(th), 0);
            if (k === 0) c.moveTo(rx, ry); else c.lineTo(rx, ry);
          }
          c.stroke();
          const [cx, cy] = xy(0, 0, 0);
          c.beginPath(); c.arc(cx, cy, Math.max(8, crashR * scale * 0.9), 0, 2 * Math.PI); c.fillStyle = "rgba(255,191,105,0.18)"; c.fill();
          c.beginPath(); c.arc(cx, cy, Math.max(4.2, crashR * scale * 0.48), 0, 2 * Math.PI); c.fillStyle = "#ffbf69"; c.fill();
          for (const o of orbits) {
            const color = o.status === "escaped" ? "#ffbf69" : o.status === "crashed" ? "#ff6b7a" : "#57dec4";
            c.beginPath(); c.strokeStyle = color + "28"; c.lineWidth = 1;
            o.pts.forEach(([ox, oy], j) => {
              const [sx, sy] = xy((ox || 0) * s, (oy || 0) * s, 0);
              if (j === 0) c.moveTo(sx, sy); else c.lineTo(sx, sy);
            });
            c.stroke();
            c.beginPath(); c.strokeStyle = color; c.lineWidth = 1.8;
            o.pts.forEach(([ox, oy, oz], j) => {
              const [sx, sy] = xy((ox || 0) * s, (oy || 0) * s, (oz || 0) * s);
              if (j === 0) c.moveTo(sx, sy); else c.lineTo(sx, sy);
            });
            c.stroke();
            const end = o.pts[o.pts.length - 1];
            const [ex, ey] = xy((end[0] || 0) * s, (end[1] || 0) * s, (end[2] || 0) * s);
            c.beginPath(); c.arc(ex, ey, 2.8, 0, 2 * Math.PI); c.fillStyle = color; c.fill();
          }
        }
        return compass();
      }
      if (result.experiment === "projectile" && Array.isArray(result.trajectories)) {
        const curves = result.trajectories.filter(pts => Array.isArray(pts) && pts.length);
        if (curves.length) {
          const flat = curves.flat();
          const maxX = Math.max(result.max_range_m || 0, ...flat.map(p => p[0] || 0), 1e-6);
          const maxZ = Math.max(result.max_height_m || 0, ...flat.map(p => p[1] || 0), 1e-6);
          const unit = Math.max(maxX / 9, maxZ / 4.5);
          const px = xm => (xm - maxX / 2) / unit;
          const pz = zm => zm / unit;
          const n = curves.length;
          const lerpColor = t => {
            const r = Math.round(87 + (177 - 87) * t);
            const g = Math.round(222 + (154 - 222) * t);
            const bl = Math.round(196 + (255 - 196) * t);
            return "#" + ((1 << 24) | (r << 16) | (g << 8) | bl).toString(16).slice(1);
          };
          stroke(px(0), -2.6, px(0), 2.6, "#afbecb", 1.5);
          curves.forEach((pts, i) => {
            const y = n > 1 ? -2.2 + 4.4 * i / (n - 1) : 0;
            const color = lerpColor(n > 1 ? i / (n - 1) : 0);
            const startX = pts[0][0] || 0;
            const endX = pts[pts.length - 1][0] || 0;
            stroke(px(startX), y, px(endX), y, color + "35", 1.2);
            c.beginPath(); c.arc(...xy(px(endX), y, 0), 2.3, 0, 2 * Math.PI); c.fillStyle = color; c.fill();
            c.beginPath(); c.strokeStyle = color; c.lineWidth = 1.8;
            pts.forEach(([xm, zm], j) => {
              const [sx, sy] = xy(px(xm), y, pz(zm));
              if (j === 0) c.moveTo(sx, sy); else c.lineTo(sx, sy);
            });
            c.stroke();
          });
        }
        return compass();
      }
      if (result.experiment === "braking" || Array.isArray(result.distances)) {
        const max = Math.max(result.limit_m, ...result.distances.flat());
        const x = m => m / max * 9 - 4.5;
        stroke(x(0), -3, x(0), 3, "#afbecb", 1.5);
        stroke(x(result.limit_m), -3, x(result.limit_m), 3, "#ffbf69", 2);
        for (const [group, values] of result.distances.entries()) {
          const color = group ? "#57dec4" : "#b19aff";
          values.forEach((distance, i) => {
            const y = (group ? .5 : -2.5) + 2 * (i + .5) / values.length;
            stroke(x(0), y, x(distance), y, color + "40", 1.5);
            c.beginPath(); c.arc(...xy(x(distance), y, 0), 2.3, 0, 2 * Math.PI); c.fillStyle = color; c.fill();
          });
        }
      }
      compass();
    };
    if (canvas.style) canvas.style.touchAction = "none";
    const syncPinch = () => {
      const [p1, p2] = pointers.values();
      drag = { x: (p1.x + p2.x) / 2, y: (p1.y + p2.y) / 2, d: Math.hypot(p2.x - p1.x, p2.y - p1.y), mode: "pinch" };
    };
    const endPointer = e => {
      if (e && e.pointerId !== undefined) {
        pointers.delete(e.pointerId);
        if (canvas.hasPointerCapture && canvas.hasPointerCapture(e.pointerId)) {
          try { canvas.releasePointerCapture(e.pointerId); } catch {}
        }
      } else {
        pointers.clear();
      }
      if (pointers.size >= 2) syncPinch();
      else if (pointers.size === 1) {
        const [p] = pointers.values();
        drag = { x: p.x, y: p.y, mode: p.mode };
      } else {
        drag = undefined;
      }
    };
    canvas.oncontextmenu = e => e.preventDefault();
    canvas.onpointerdown = e => {
      if (e.pointerType !== "touch" && e.button !== undefined && e.button !== 0 && e.button !== 1 && e.button !== 2) return;
      e.preventDefault?.();
      const mode = e.button === 2 ? "pan" : e.button === 1 ? (e.shiftKey ? "orbit" : "pan") : (e.shiftKey ? "pan" : "orbit");
      pointers.set(e.pointerId, { x: e.clientX, y: e.clientY, mode });
      try { canvas.setPointerCapture(e.pointerId); } catch {}
      if (pointers.size >= 2) syncPinch();
      else drag = { x: e.clientX, y: e.clientY, mode };
    };
    canvas.onpointermove = e => {
      const p = pointers.get(e.pointerId);
      if (!p) return;
      if (e.pointerType !== "touch" && e.buttons === 0) return endPointer(e);
      const dx = e.clientX - p.x, dy = e.clientY - p.y;
      p.x = e.clientX; p.y = e.clientY;
      if (pointers.size >= 2) {
        const [p1, p2] = pointers.values();
        const mx = (p1.x + p2.x) / 2, my = (p1.y + p2.y) / 2, dist = Math.hypot(p2.x - p1.x, p2.y - p1.y);
        if (drag && drag.mode === "pinch") {
          if (drag.d > 0 && dist > 0) {
            const next = Math.max(.4, Math.min(5, zoom * dist / drag.d));
            const k = next / zoom;
            panX *= k; panY *= k; zoom = next;
          }
          panX += mx - drag.x;
          panY += my - drag.y;
        }
        drag = { x: mx, y: my, d: dist, mode: "pinch" };
        draw();
        return;
      }
      if (p.mode === "pan") {
        panX += dx;
        panY += dy;
      } else {
        angle -= dx * .007;
        pitch = Math.max(-1.48, Math.min(1.56, pitch + dy * .007));
      }
      drag = { x: p.x, y: p.y, mode: p.mode };
      draw();
    };
    canvas.onpointerup = endPointer;
    canvas.onpointercancel = endPointer;
    canvas.onlostpointercapture = endPointer;
    canvas.ondblclick = () => { angle = -.48; pitch = Math.asin(.56); zoom = 1; panX = 0; panY = 0; draw(); };
    canvas.onwheel = e => {
      e.preventDefault();
      const rect = canvas.getBoundingClientRect?.() || { left: 0, top: 0, width: stage.clientWidth, height: stage.clientHeight };
      const mx = (e.clientX ?? rect.left + rect.width / 2) - rect.left - rect.width / 2;
      const my = (e.clientY ?? rect.top + rect.height / 2) - rect.top - rect.height / 2;
      const next = Math.max(.4, Math.min(5, zoom * Math.exp(-e.deltaY * .002)));
      const k = next / zoom;
      panX = mx + (panX - mx) * k;
      panY = my + (panY - my) * k;
      zoom = next;
      draw();
    };
    if (typeof ResizeObserver === "function") {
      this.observer = new ResizeObserver(draw);
      this.observer.observe(stage);
    }
    let linkSeq = 0;
    const clearLinks = () => { linkSeq++; links.empty(); };
    const refreshLinks = exp => {
      const seq = ++linkSeq;
      links.empty();
      if (!exp || !this.eklenti?.veri) return;
      let data;
      try { data = this.eklenti.veri(false); } catch { return; }
      if (!data?.harita) return;
      Promise.all([data.harita, Promise.resolve(data.bulgular).catch(() => null)]).then(([graph, findings]) => {
        if (seq !== linkSeq || !graph?.notlar) return;
        const modelName = exp + "-model";
        const prefix = exp + "-";
        const matched = [];
        const matchedIdx = new Set();
        graph.notlar.forEach((n, idx) => {
          if (n.ad === modelName || n.ad.startsWith(prefix) || n.ad.startsWith("run-")) {
            matched.push(n.ad);
            matchedIdx.add(idx);
          }
        });
        if (!matched.length) return;
        const counts = { "=": 0, "≈": 0, "≠": 0 };
        for (const [a, b, mark] of graph.baglar || []) {
          if ((matchedIdx.has(a) || matchedIdx.has(b)) && Object.hasOwn(counts, mark)) counts[mark]++;
        }
        const missing = (findings?.bosluk || []).filter(x => matched.includes(x.a) || matched.includes(x.b)).length;
        links.empty();
        const shown = matched.includes(modelName)
          ? [modelName, ...matched.filter(n => n !== modelName).slice(0, 2)]
          : matched.slice(0, 3);
        for (const name of shown) {
          const btn = links.createEl("button", { cls: "dg-link-btn", text: name });
          btn.onclick = () => this.eklenti.info?.(name);
        }
        for (const [mark, cls] of [["=", "dg-badge"], ["≈", "dg-badge dg-badge-warn"], ["≠", "dg-badge dg-badge-err"]]) {
          if (counts[mark]) links.createSpan({ cls, text: mark + " " + counts[mark] });
        }
        if (missing) links.createSpan({ cls: "dg-badge", text: "? " + missing });
      }).catch(() => {});
    };
    const showResult = (parsed, code = "") => {
      const isScene = !!(parsed && typeof parsed === "object" && parsed.experiment === "scene" && (Array.isArray(parsed.curves) || Array.isArray(parsed.points) || Array.isArray(parsed.rings)));
      const isOrbit = !!(parsed && typeof parsed === "object" && parsed.experiment === "orbit" && Array.isArray(parsed.orbits));
      const isProjectile = !!(parsed && typeof parsed === "object" && parsed.experiment === "projectile" && Array.isArray(parsed.trajectories));
      const isBraking = !!(parsed && typeof parsed === "object" && typeof parsed.samples_per_group === "number" && Array.isArray(parsed.distances));
      if (!isScene && !isOrbit && !isProjectile && !isBraking) return false;
      result = parsed;
      readout.empty();
      if (isScene) {
        if (Array.isArray(result.readout)) {
          for (const pair of result.readout.slice(0, 6)) {
            if (Array.isArray(pair) && pair.length >= 2) readout.createSpan({ text: pair[0] + "  " + pair[1] });
          }
        }
        if (code) log.setText(code.split("\n")[0].slice(0, 64) + "  ·  " + (result.device || "lua") + "  ·  " + (result.title || "3D scene"));
      } else if (isOrbit) {
        readout.createSpan({ text: "Bound  " + result.bound_orbits + "/" + result.samples });
        readout.createSpan({ text: "Escaped  " + result.escaped });
        readout.createSpan({ text: "Crashed  " + result.crashed });
        if (code) log.setText(code + "  ·  " + result.device + "  ·  orbital mechanics");
      } else if (isProjectile) {
        readout.createSpan({ text: "Range  " + result.min_range_m + "–" + result.max_range_m + " m" });
        readout.createSpan({ text: "Peak  " + result.max_height_m + " m" });
        readout.createSpan({ text: "Angle  " + result.angle_deg + "°" });
        if (code) log.setText(code + "  ·  " + result.device + "  ·  synthetic projectile");
      } else {
        for (const [label, value] of [["Low", result.low_friction_pass], ["High", result.high_friction_pass]]) {
          readout.createSpan({ text: label + " friction  " + value + "/" + result.samples_per_group });
        }
        readout.createSpan({ text: "Limit  " + result.limit_m + " m" });
        if (code) log.setText(code + "  ·  " + result.device + "  ·  synthetic braking");
      }
      refreshLinks(isScene ? "scene" : isOrbit ? "orbit" : isProjectile ? "projectile" : "braking");
      draw();
      return true;
    };
    this.setResult = showResult;
    draw();
    const stopJob = () => {
      if (!this.child) return false;
      this.child.kill();
      this.child = null;
      log.setText("Stopped.");
      return true;
    };
    const runJob = raw => {
      const code = String(raw ?? "").trim();
      if (!code) return;
      if (code === "linux") { input.value=""; this.eklenti.ac(TUR.alan); return; }
      if (code === "stop") { input.value=""; if (!stopJob()) log.setText("Nothing running."); return; }
      if (this.child) return;
      if (code === "clear") { result=null; input.value=""; log.setText(""); readout.empty(); clearLinks(); draw(); return; }
      if (code === "help") return log.setText("return braking(speed, limit, samples)  ·  return projectile(speed, angle, samples)  ·  return orbit(1.0, 25, 4096)  ·  scene.curve / scene.point / scene.ring  ·  gpu / cpu / colab / colab gpu / ssh return ...  ·  local v=4; return v^2  ·  print(...)  ·  Shift+Enter newline  ·  ↑ recall  ·  linux  ·  save to active source / save vault  ·  clear  ·  drag/shift+mid orbit · mid/right/shift+drag pan · scroll zoom · Esc/stop cancel · dblclick reset");
      if (code === "save" || code === "save vault") {
        if (!result?.markdown) return log.setText("Run a simulation first.");
        const exp = typeof result.experiment === "string" && /^[a-z0-9_-]+$/i.test(result.experiment) ? result.experiment : "braking";
        const file = exp + "-" + Date.now() + ".md";
        input.value="";
        if (code === "save" && ["kopru", "kapi"].includes(this.eklenti?.ayar?.kaynak)) {
          const trial = result;
          if (trial.boardNote) return log.setText("Already saved · " + trial.boardNote);
          if (trial.saving) return;
          trial.saving = true;
          log.setText("Saving to ESP32…");
          this.eklenti.kaynak.saveTrial(trial.markdown).then(name => {
            trial.boardNote = name;
            this.eklenti.sonVeri = null;
            if (result === trial) { log.setText("Saved on ESP32 · " + name); refreshLinks(exp); }
          }).catch(e => {
            if (result === trial) log.setText("Check ESP32 history before retrying · " + e.message);
          }).finally(() => { trial.saving = false; });
          return;
        }
        this.app.vault.create(file, result.markdown).then(() => { log.setText("Saved in this vault · "+file); refreshLinks(exp); }, e=>log.setText(e.message));
        return;
      }
      if (!PC) return log.setText("Local simulation requires desktop.");
      if (code.length > 16384) return log.setText("Input exceeds 16384 characters.");
      const home = path.join(os.homedir(), ".dugerior");
      const python = process.env.DUGERIOR_PYTHON || path.join(home,"playground","bin","python");
      const script = path.join(home,"app","playground","experiment.py");
      if (!path.isAbsolute(python) || !fs.existsSync(python) || !fs.existsSync(script)) return log.setText("Install the optional Playground environment first.");
      const cloudMatch = /^colab(?:\s+(gpu(?::(?:t4|l4|a100))?))?\s+(?!=)/i.exec(code);
      const isCloud = !!cloudMatch;
      const isGpu = !!(cloudMatch && cloudMatch[1]);
      const isSsh = /^ssh\s+(?!=)/i.test(code);
      const isLocalDevice = /^(?:gpu|cpu)\s+(?!=)/i.test(code);
      const isExperiment = isCloud || isSsh || isLocalDevice || /\b(braking|projectile|orbit|scene)\b/i.test(code);
      if (isExperiment) { result=null; readout.empty(); clearLinks(); draw(); }
      last=code; input.value=""; log.setText(code+(isSsh ? "  ·  running over SSH…" : isGpu ? "  ·  running on Colab GPU…" : isCloud ? "  ·  running on Colab…" : "  ·  running…"));
      const opts = { timeout: isCloud ? 290000 : isSsh ? 200000 : 30000, maxBuffer: 65536 };
      if (isSsh) {
        const sshHost = this.eklenti?.ayar?.sshHost || process.env.DUGERIOR_SSH_HOST || "";
        const sshPython = this.eklenti?.ayar?.sshPython || "";
        opts.env = { ...process.env, DUGERIOR_SSH_HOST: sshHost, ...(sshPython ? { DUGERIOR_SSH_PYTHON: sshPython } : {}) };
      }
      const child = execFile(python, ["-I","-B",script,"--plot"], opts, (err,out,stderr) => {
        if (this.child !== child) return;
        this.child=null;
        if (err) {
          if (isExperiment) { result=null; readout.empty(); clearLinks(); draw(); }
          const msg = (stderr || "").trim().split("\n").pop();
          return log.setText(msg || (err.killed ? (isSsh ? "SSH simulation timed out." : isCloud ? "Colab simulation timed out." : "Simulation timed out.") : "Simulation failed."));
        }
        try {
          const parsed = JSON.parse(out);
          if (parsed && typeof parsed.output === "string") {
            log.setText(parsed.output);
            return;
          }
          if (parsed && typeof parsed.value === "number") {
            log.setText(code+"  =  "+parsed.value);
            return;
          }
          if (!showResult(parsed, code)) {
            if (isExperiment) { result=null; readout.empty(); clearLinks(); draw(); }
            return log.setText("Invalid simulation output.");
          }
        } catch {
          if (isExperiment) { result=null; readout.empty(); clearLinks(); draw(); }
          log.setText("Invalid simulation output.");
        }
      });
      this.child = child;
      child.stdin.on("error",()=>{});
      child.stdin.end(code);
    };
    this.runJob = runJob;
    input.onkeydown = e => {
      if (e.key === "Escape") { if (stopJob()) e.preventDefault(); return; }
      if (e.key === "ArrowUp" && last && !input.value) { input.value=last; resizeInput(); e.preventDefault(); return; }
      if (e.key !== "Enter" || e.shiftKey) return;
      e.preventDefault();
      if (input.value.trim() === "stop") { input.value=""; resizeInput(); if (!stopJob()) log.setText("Nothing running."); return; }
      if (this.child) return;
      runJob(input.value);
      resizeInput();
    };
  }
}
// Obsidian custom icons use a 100 × 100 viewBox. The eyes are transparent.
const MAP_ICON = "dugerior-planaria";
const MAP_SVG = `
<g fill="none" stroke="currentColor" stroke-width="7" stroke-linecap="round">
  <path d="M31 43C11 55 1 68 6 75C12 84 39 77 62 65S100 38 94 31C91 27 85 26 76 28"/>
</g>
<path fill="currentColor" stroke="none" fill-rule="evenodd" d="
  M49 5C39 5 30 16 24 28Q21 35 31 34Q41 32 40 40C39 49 36 54 39 65L59 56C55 46 65 40 63 34Q81 38 74 26C67 14 59 5 49 5Z
  M36 23a5 5 0 1 0 10 0a5 5 0 1 0 -10 0Z
  M53 23a5 5 0 1 0 10 0a5 5 0 1 0 -10 0Z
  M48 80L65 72Q66 88 43 96Q52 86 48 80Z"/>
<circle cx="83" cy="50" r="8" fill="currentColor" stroke="none"/>`;
var HaritaSekmesi = class extends Sekme {
  getIcon() { return MAP_ICON; }
  getViewType() {
    return TUR.harita;
  }
  getDisplayText() {
    return "Memory map";
  }
  onOpen() {
    this.contentEl.addClass("dugerior-harita");
    this.yenile(true);
    this.scoreTimer = setInterval(async () => {
      if (this.checking || !this.dolu || !this.contentEl.isConnected ||
          this.contentEl.ownerDocument.hidden || !this.contentEl.getClientRects().length) return;
      this.checking = true;
      const revision = this.tur;
      try {
        const fresh = await this.eklenti.kaynak.noktalar();
        const fingerprint = fresh.map(row => [row[4], row[2]]);
        if (revision === this.tur && JSON.stringify(fingerprint) !== this.lastScores) {
          this.eklenti.veri(true, fresh);
          this.eklenti.hepsiniYenile(true);
        }
      } catch {
        // Keep the last map until the next successful poll.
      } finally { this.checking = false; }
    }, 90000); // the board indexes only while idle (about 60 s), faster polling keeps interrupting it
  }
  onClose() {
    this.tur++;
    clearInterval(this.scoreTimer);
    this.kapat?.();
  }
  yenile(zorla) {
    return this.doldur(async () => {
      const state = this.eklenti.veri(zorla);
      const harita = await state.harita;
      const points = await state.noktalar;
      return (kutu) => {
        this.lastScores = JSON.stringify(points.map(row => [row[4], row[2]]));
        this.kapat?.();
        this.kapat = null;
        if (!harita.notlar.length) {
          kutu.createDiv({ cls: "dugerior-bekle", text: "No experiences yet." });
          return;
        }
        this.kapat = haritaCiz(kutu.createDiv({ cls: "dugerior-alan" }), harita, (ad) => this.eklenti.notAc(ad, this.leaf), ad => this.eklenti.info(ad));
      };
    });
  }
};
var NotSekmesi = class extends Sekme {
  getViewType() {
    return TUR.not;
  }
  getDisplayText() {
    return this.ad || "Experience";
  }
  getState() {
    return { ...super.getState(), ad: this.ad };
  }
  async setState(durum, sonuc) {
    await super.setState(durum, sonuc);
    if (typeof durum?.ad !== "string" || durum.ad === this.ad) return;
    this.ad = durum.ad;
    this.dolu = false;
    sonuc.history = true;
    this.leaf.updateHeader?.();
    this.yenile();
  }
  onOpen() {
    this.contentEl.addClass("dugerior-not");
  }
  onClose() {
    this.tur++;
  }
  yenile(zorla) {
    const ad = this.ad;
    if (!ad) return;
    return this.doldur(async () => {
      const okunan = this.eklenti.kaynak.not(ad), v = this.eklenti.veri(zorla), metin = await okunan, tur = this.tur;
      return async (kutu) => {
        const ic = kutu.createDiv({ cls: "markdown-rendered markdown-preview-view dugerior-metin" });
        ic.createEl("button", { text: "Note info · Ctrl I" }).onclick = () => this.eklenti.info(ad);
        const card = await this.eklenti.kaynak.card(ad, metin);
        if (PC && typeof card?.rerun === "string" && /^return (braking|projectile|orbit)\([0-9., ]+\)$/.test(card.rerun.trim())) {
          ic.createEl("button", { text: "Run in Playground" }).onclick = async () => {
            await this.eklenti.ac(TUR.play);
            (this.app || this.eklenti.app).workspace.getLeavesOfType?.(TUR.play)?.[0]?.view?.runJob?.(card.rerun);
          };
        }
        ic.addEventListener("keydown", e => { if (infoKey(e)) this.eklenti.info(ad); });
        const guvenli = metin.replace(/^([ \t>*+-]*(?:\d+[.)][ \t]+)?)(`{3,}|~{3,})[^\n`]*$/gm, "$1$2");
        await MarkdownRenderer.render(this.app, guvenli, ic, "", this);
        ic.addEventListener("click", async (e) => {
          const a = e.target.closest?.("a.internal-link");
          if (!a) return;
          e.preventDefault();
          e.stopPropagation();
          const adlar = await v.noktalar.then((n) => n.map((x) => x[4]), () => []);
          const hedef = bagHedefi(adlar, a.dataset.href || a.getAttribute("href") || "");
          if (hedef) this.eklenti.notAc(hedef, this.leaf);
        }, true);
        const ekle = (p, yaz) => p.then((x) => {
          if (tur === this.tur) yaz(x);
        }).catch(() => {
        });
        const alt = ic.createDiv(), alt2 = ic.createDiv();
        ekle(v.harita, (h) => this.baglar(alt, ad, h));
        ekle(v.bulgular, (b) => this.ilgiliBulgular(alt2, ad, b));
      };
    });
  }
  baglar(ust, ad, h) {
    const bag = h.baglar.map(([x, y, tur]) => ({ a: h.notlar[x].ad, b: h.notlar[y].ad, tur })).filter((c) => c.a === ad || c.b === ad);
    if (bag.length) {
      ust.createEl("h4", { text: "Relations" });
      const gorulen = /* @__PURE__ */ new Set();
      for (const c of bag.sort((x, y) => "≠=≈-".indexOf(x.tur) - "≠=≈-".indexOf(y.tur))) {
        const obur = c.a === ad ? c.b : c.a, an = c.tur + obur;
        if (obur === ad || gorulen.has(an)) continue;
        gorulen.add(an);
        const s = ust.createDiv({ cls: "dugerior-bulgu" });
        s.createSpan({ cls: c.tur === "≠" ? "dugerior-isaret zit" : "dugerior-isaret", text: `${c.tur === "-" ? "·" : c.tur} ` });
        this.baglanti(s, obur);
        s.createSpan({ cls: "dugerior-kanit", text: `  ${ANLAM[c.tur] || ""}` });
      }
    }
  }
  ilgiliBulgular(ust, ad, b) {
    const ilgili = [...b.celiski, ...b.sonuc, ...b.soru].filter((x) => x.a === ad || x.b === ad);
    if (ilgili.length) {
      ust.createEl("h4", { text: "Related findings" });
      for (const x of ilgili) this.bulgu(ust, x, "because");
    }
  }
};
var BulguSekmesi = class extends Sekme {
  getViewType() {
    return TUR.bulgu;
  }
  getDisplayText() {
    return "Findings";
  }
  onOpen() {
    this.contentEl.addClass("dugerior-not");
    this.yenile();
  }
  onClose() {
    this.tur++;
  }
  yenile(zorla) {
    return this.doldur(async () => {
      const b = await this.eklenti.veri(zorla).bulgular;
      return (kutu) => {
        const ic = kutu.createDiv({ cls: "markdown-rendered markdown-preview-view dugerior-metin" });
        const bolum = (ad, liste, acik, aciklama) => {
          if (!liste.length) return;
          ic.createEl("h3", { text: ad });
          ic.createEl("p", { cls: "dugerior-kanit", text: acik });
          for (const x of liste) this.bulgu(ic, x, aciklama);
        };
        bolum("Contradictions", b.celiski, "These claims cannot both be true.", "because");
        bolum("New conclusions", b.sonuc, "Inferred from recorded relations.", "because");
        bolum("Open questions", b.soru, "The relations do not determine an answer.", "known");
        bolum("Possible missing links", b.bosluk, "These experiences share neighbors but have no direct link.", "shared");
        if (!ic.childElementCount) ic.createEl("p", { text: "No findings yet. Add =, ≈ or ≠ relations to explore connections." });
      };
    });
  }
};
var ISLER = { write: "wrote", append: "appended to", replace: "edited", delete: "deleted", undo: "restored", yaz: "wrote", ekle: "appended to", degistir: "edited", "değiştir": "edited", sil: "deleted", geri: "restored" };
var AlanSekmesi = class extends Sekme {
  getViewType() {
    return TUR.alan;
  }
  getDisplayText() {
    return "System workspace";
  }
  onOpen() {
    this.contentEl.addClass("dugerior-not");
    this.yenile();
  }
  onClose() {
    this.durdur();
    this.tur++;
  }
  durdur() {
    if (this.canli) {
      clearInterval(this.canli);
      this.canli = null;
    }
  }
  yenile() {
    this.durdur();
    return this.doldur(async () => {
      const k = this.eklenti.kaynak, kart = this.eklenti.ayar.kaynak !== "klasor";
      const durum = kart ? await k.durum().catch(() => null) : null;
      const programlar = kart && durum ? await k.programlar().catch(() => null) : [];
      const degisen = (!kart || durum) ? await k.degisiklikler().catch(() => null) : null;
      const tur = this.tur;
      return (kutu) => {
        if (tur !== this.tur) return;
        this.durdur();
        const ic = kutu.createDiv({ cls: "markdown-rendered markdown-preview-view dugerior-metin" });
        const bar = ic.createDiv({ cls: "dugerior-system" });
        const head = bar.createDiv({ cls: "dugerior-system-head" });
        head.createEl("strong", { text: kart ? "ESP32 · Linux" : "Local engine" });
        head.createEl("button", { text: "Refresh" }).onclick = () => this.yenile();
        const metrikKutusu = bar.createDiv();
        const saat = (d) => [d.getHours(), d.getMinutes(), d.getSeconds()].map(v => String(v).padStart(2, "0")).join(":");
        let sonDurum = durum, sonAn = durum ? new Date() : null, bayat = false, sonHata = "";
        const metrikCiz = () => {
          metrikKutusu.empty();
          if (sonDurum) {
            const { total, free, processes, uptime } = sonDurum;
            const time = [Math.floor(uptime / 3600), Math.floor(uptime / 60) % 60, uptime % 60]
              .map(value => String(value).padStart(2, "0")).join(":");
            const metrics = metrikKutusu.createDiv({ cls: "dugerior-metrics" });
            for (const [label, value] of [["Uptime", time], ["Processes", processes], ["Free memory", free + " / " + total + " KB"]]) {
              const field = metrics.createDiv();
              field.createEl("small", { text: label });
              field.createEl("div", { text: String(value) });
            }
            if (total > 0) metrikKutusu.createEl("progress", { attr: { max: String(total), value: String(total - free), "aria-label": "Memory in use" } });
            if (kart) {
              const etiket = bayat
                ? `Stale${sonAn ? ` · last updated ${saat(sonAn)}` : ""}${sonHata ? ` · ${sonHata}` : ""}`
                : `Live · updated ${sonAn ? saat(sonAn) : "just now"}`;
              metrikKutusu.createDiv({ cls: bayat ? "dugerior-isaret zit" : "dugerior-kanit", text: etiket });
            }
          } else {
            metrikKutusu.createEl("p", { text: kart ? "System metrics unavailable." : "Select an ESP32 in Dugerior settings to inspect Linux and Lua." });
            if (kart && bayat) metrikKutusu.createDiv({ cls: "dugerior-isaret zit", text: `Stale${sonHata ? ` · ${sonHata}` : ""}` });
          }
        };
        metrikCiz();
        const links = bar.createDiv({ cls: "dugerior-system-links" });
        for (const [label, view] of [["Memory map", TUR.harita], ["Findings", TUR.bulgu]]) {
          links.createEl("button", { text: label }).onclick = () => this.eklenti.ac(view);
        }
        if (kart) {
          const procBtn = links.createEl("button", { text: "Show processes" });
          const procBox = bar.createDiv();
          let procBusy = false;
          procBtn.onclick = async () => {
            if (procBusy) return;
            procBusy = true;
            procBtn.disabled = true;
            procBox.empty();
            procBox.createDiv({ cls: "dugerior-kanit", text: "Reading processes from ESP32…" });
            try {
              const out = await k.sor("sistem", "surecler");
              if (tur !== this.tur || !this.contentEl?.isConnected) return;
              procBox.empty();
              procBox.createEl("pre").createEl("code", { text: String(out || "").trim() || "No processes reported." });
            } catch (e) {
              if (tur !== this.tur || !this.contentEl?.isConnected) return;
              procBox.empty();
              procBox.createDiv({ cls: "dugerior-isaret zit", text: e?.message || "Failed to read processes." });
            } finally {
              procBusy = false;
              if (tur === this.tur && this.contentEl?.isConnected) procBtn.disabled = false;
            }
          };
          let tickBusy = false;
          const gorunurMu = () => {
            if (tur !== this.tur || !this.contentEl?.isConnected) return false;
            if (typeof document !== "undefined" && document.visibilityState === "hidden") return false;
            const ws = this.app?.workspace;
            if (!ws) return true;
            if (ws.activeLeaf) return ws.activeLeaf === this.leaf;
            if (typeof ws.getMostRecentLeaf === "function") return ws.getMostRecentLeaf() === this.leaf;
            return true;
          };
          this.canli = setInterval(async () => {
            if (tickBusy || !gorunurMu()) return;
            tickBusy = true;
            try {
              const guncel = await k.durum();
              if (tur !== this.tur || !this.contentEl?.isConnected) return;
              if (guncel) {
                sonDurum = guncel;
                sonAn = new Date();
                bayat = false;
                sonHata = "";
              } else {
                bayat = true;
                sonHata = "Metrics unavailable";
              }
              metrikCiz();
            } catch (e) {
              if (tur !== this.tur || !this.contentEl?.isConnected) return;
              bayat = true;
              sonHata = e?.message || "Connection error";
              metrikCiz();
            } finally {
              tickBusy = false;
            }
          }, 60000); // each poll interrupts idle indexing on the board
          ic.createEl("h3", { text: "Saved Lua programs" });
          if (!programlar?.length) ic.createEl("p", { cls: "dugerior-kanit", text: durum && programlar ? "No programs saved on this board." : "Program list unavailable. Refresh to retry." });
          for (const p of programlar || []) {
            this.acilir(ic, p, async (yer) => {
              yer.createEl("pre").createEl("code", { text: await k.program(p) });
            });
          }
        }
        ic.createEl("h3", { text: "Recent memory changes" });
        if (!degisen?.length) ic.createEl("p", { cls: "dugerior-kanit", text: degisen ? "No changes." : "History unavailable. Refresh to retry." });
        for (const x of degisen || []) {
          const s = ic.createDiv({ cls: "dugerior-bulgu" });
          this.baglanti(s, x.ad);
          s.createSpan({ cls: "dugerior-kanit", text: `  ${x.kim && x.kim !== "-" ? `${x.kim} ` : ""}${ISLER[x.is] || x.is}  ${x.an.startsWith("1970") ? "" : x.an}` });
        }
      };
    });
  }
  // Tıklayınca açılan satır; oku verilirse içi ilk açılışta karttan gelir.
  acilir(ust, baslik, oku) {
    const a = ust.createEl("details", { cls: "dugerior-bulgu" });
    a.createEl("summary", { text: baslik });
    const yer = a.createDiv();
    if (oku) a.addEventListener("toggle", async () => {
      if (!a.open || a.dataset.okundu) return;
      a.dataset.okundu = "1";
      yer.setText("Reading from ESP32…");
      try {
        const gecici = createDiv();
        await oku(gecici);
        yer.empty();
        yer.append(gecici);
      } catch (e) {
        yer.setText(e.message);
        delete a.dataset.okundu;
      }
    });
    return yer;
  }
};
const LINK_LABELS = { unlinked: "No links", plain: "Plain links only", claims: "Has claims" };
const SCORE_LABELS = { unscored: "No scores", partial: "One score", scored: "Both scores" };
var ListeSekmesi = class extends Sekme {
  constructor(leaf, eklenti) {
    super(leaf, eklenti);
    this.navigation = false;
  }
  getViewType() {
    return TUR.liste;
  }
  getDisplayText() {
    return this.eklenti?.ayar.kaynak !== "klasor" ? "ESP32 memory" : "Local memory";
  }
  onOpen() {
    this.contentEl.addClass("dugerior-liste");
    this.yenile();
  }
  onClose() {
    this.tur++;
  }
  yenile(zorla) {
    return this.doldur(async () => {
      const data = this.eklenti.veri(zorla);
      const noktalar = await data.noktalar;
      return (kutu) => {
        const filters = kutu.createDiv({ cls: "dugerior-filters" });
        const select = (label, labels, key) => {
          const el = filters.createEl("select", { attr: { "aria-label": label } });
          for (const [value, text] of Object.entries({ all: label, ...labels })) el.createEl("option", { text, attr: { value } });
          el.value = this[key] || "all";
          el.disabled = true;
          el.onchange = () => { this[key] = el.value; refresh(); };
          return el;
        };
        const links = select("All links", LINK_LABELS, "linkFilter");
        const scores = select("All scores", SCORE_LABELS, "scoreFilter");
        const status = filters.createEl("small", { text: "Loading links…", attr: { role: "status" } });
        const rows = new Map();
        let graph;
        const refresh = () => {
          let count = 0;
          for (const n of graph.notlar) {
            const visible = (links.value === "all" || n.relation === links.value) &&
              (scores.value === "all" || n.rating === scores.value);
            rows.get(n.ad).hidden = !visible;
            if (visible) count++;
          }
          status.setText(count + " of " + rows.size + " notes");
        };
        for (const ad of noktalar.map((n) => n[4]).sort((a, b) => a.localeCompare(b, "tr", { numeric: true }))) {
          const s = kutu.createDiv({ cls: "tree-item-self nav-file-title is-clickable dugerior-satir", text: ad });
          rows.set(ad, s);
          s.dataset.ad = ad;
          s.title = "Ctrl I · Inspect links without opening the note";
          s.tabIndex = 0;
          s.onclick = () => this.eklenti.notAc(ad);
          s.onkeydown = (e) => {
            if (infoKey(e)) return this.eklenti.info(ad);
            if (e.key === "Enter") s.click();
          };
        }
        data.harita.then(h => {
          graph = h;
          links.disabled = scores.disabled = false;
          refresh();
        }, () => status.setText("Links unavailable · showing all notes"));
        this.isaretle(this.eklenti.acikNot);
      };
    });
  }
  isaretle(ad) {
    for (const s of this.contentEl.querySelectorAll(".dugerior-satir")) s.classList.toggle("is-active", s.dataset.ad === ad);
  }
};
module.exports = class Dugerior extends Plugin {
  async onload() {
    const saved = await this.loadData();
    this.ayar = { ...VARSAYILAN, listeKuruldu: !!saved?.listeKuruldu };
    // Keep machine-specific executable paths out of synced vault settings.
    if (PC) Object.assign(this.ayar, this.app.loadLocalStorage("dugerior-connection") || {});
    this.kaynak = new Kaynak(this.ayar, () => this.giris());
    this.registerView(TUR.harita, (l) => new HaritaSekmesi(l, this));
    this.registerView(TUR.not, (l) => new NotSekmesi(l, this));
    this.registerView(TUR.bulgu, (l) => new BulguSekmesi(l, this));
    this.registerView(TUR.play, (l) => new PlaygroundView(l, this));
    this.registerView(TUR.alan, (l) => new AlanSekmesi(l, this));
    this.registerView(TUR.liste, (l) => new ListeSekmesi(l, this));
    // Leave the current layout intact until the user opens a Dugerior view.
    require("obsidian").addIcon(MAP_ICON, MAP_SVG);
    this.addRibbonIcon(MAP_ICON, `${this.manifest.name}: memory map`, () => this.ac(TUR.harita));
    this.addCommand({ id: "harita", name: "Open memory map", callback: () => this.ac(TUR.harita) });
    this.addCommand({ id: "liste", name: "Browse experiences", callback: () => this.listeAc(true) });
    this.addCommand({ id: "bulgular", name: "Open findings", callback: () => this.ac(TUR.bulgu) });
    this.addRibbonIcon("box", `${this.manifest.name}: Playground`, () => this.ac(TUR.play));
    this.addCommand({ id: "playground", name: "Open Playground", callback: () => this.ac(TUR.play) });
    this.addCommand({ id: "alan", name: "Open system workspace", callback: () => this.ac(TUR.alan) });
    this.addCommand({ id: "yenile", name: "Refresh from source", callback: () => this.hepsiniYenile() });
    registerBoardPacks(this);
    this.addSettingTab(new Ayarlar(this.app, this));
    this.registerEvent(this.app.workspace.on("active-leaf-change", (l) => {
      if (l?.view instanceof Sekme && l.view.dolu && this.an && Date.now() - this.an > ESKI) this.hepsiniYenile();
    }));
  }
  // Bütün sekmeler aynı okumayı paylaşır. Kart yavaş olduğu için parçalar ayrı gelir: önce adlar, sonra harita, sonra bulgular.
  veri(zorla, fresh) {
    if (zorla || !this.sonVeri) {
      this.an = Date.now();
      const k = this.kaynak, noktalar = fresh ? Promise.resolve(fresh) : k.noktalar(), harita = noktalar.then((n) => k.harita(n));
      let findings;
      const reset = () => { if (this.sonVeri === is) this.sonVeri = null; };
      const is = { noktalar, harita, get bulgular() {
        if (!findings) {
          findings = harita.then(() => k.bulgular());
          findings.catch(reset);
        }
        return findings;
      } };
      this.sonVeri = is;
      harita.catch(reset);
    }
    return this.sonVeri;
  }
  hepsiniYenile(reuse = false) {
    if (!reuse) this.sonVeri = null;
    for (const t of Object.values(TUR)) for (const l of this.app.workspace.getLeavesOfType(t)) if (l.view instanceof Sekme) l.view.yenile();
  }
  async ac(tur) {
    const w = this.app.workspace;
    let l = w.getLeavesOfType(tur)[0];
    if (!(l?.view instanceof Sekme)) {
      l ||= w.getLeaf("tab");
      await l.setViewState({ type: "empty" });
      await l.setViewState({ type: tur, active: true });
    }
    await w.revealLeaf(l);
  }
  // Liste yoksa sol kenara eklenir. Kullanıcı kapattıysa açılışta geri getirilmez.
  async listeAc(istendi) {
    const w = this.app.workspace;
    let l = w.getLeavesOfType(TUR.liste)[0];
    if (l && !(l.view instanceof ListeSekmesi)) {
      await l.setViewState({ type: "empty" });
      await l.setViewState({ type: TUR.liste, active: true });
    }
    if (!l && !istendi && this.ayar.listeKuruldu) return;
    if (!l) {
      l = w.getLeftLeaf(false);
      if (!l) return;
      await l.setViewState({ type: TUR.liste, active: true });
      if (!this.ayar.listeKuruldu) {
        this.ayar.listeKuruldu = true;
        await this.saveData({ listeKuruldu: this.ayar.listeKuruldu });
      }
      istendi = true;
    }
    if (istendi) await w.revealLeaf(l);
  }
  // Not, haritadan gelince yanında, listeden gelince ortada açılır; açık bir not sekmesi varsa o kullanılır.
  async info(ad) {
    const modal = new (require("obsidian").Modal)(this.app);
    modal.titleEl.setText(ad);
    modal.open();
    const body = modal.contentEl;
    body.setText("Loading links…");
    const show = async name => {
      const data = this.veri(false);
      const [points, graph] = await Promise.all([data.noktalar, data.harita]);
      const i = graph.notlar.findIndex(n => n.ad === name);
      if (i < 0) return body.setText("Note no longer in the map.");
      modal.titleEl.setText(name);
      body.empty();
      const n = graph.notlar[i];
      body.createEl("p", { text: points[i][3] + " chunks · " + LINK_LABELS[n.relation] });
      let card;
      try { card = await this.kaynak.card(name); }
      catch { body.createEl("p", {text: "Summary unavailable."}); }
      if (card) for (const [key, value] of Object.entries(card)) {
        body.createEl("p", { text: key[0].toUpperCase() + key.slice(1).replaceAll("_"," ") + ": " + value });
      }
      const metrics = body.createDiv({ cls: "dugerior-metrics" });
      for (const [label, value] of [["Success", n.puan.basari], ["Speed", n.puan.hiz]]) {
        const field = metrics.createDiv();
        field.createEl("small", { text: label });
        field.createEl("div", { text: value === null ? "Unscored" : String(value) });
      }
      body.createEl("button", { text: "Read full note" }).onclick = () => { modal.close(); this.notAc(name); };
      if (PC && typeof card?.rerun === "string" && /^return (braking|projectile|orbit)\([0-9., ]+\)$/.test(card.rerun.trim())) {
        body.createEl("button", { text: "Run in Playground" }).onclick = async () => {
          modal.close();
          await this.ac(TUR.play);
          this.app.workspace.getLeavesOfType?.(TUR.play)?.[0]?.view?.runJob?.(card.rerun);
        };
      }
      const edges = graph.baglar.filter(([a, b]) => a === i || b === i);
      body.createEl("h4", { text: "Direct links (" + edges.length + ")" });
      if (!edges.length) body.createEl("p", { text: "No incoming or outgoing links. This note stands alone." });
      for (const [a,b,mark] of edges) {
        const target = graph.notlar[a === i ? b : a].ad;
        const row = body.createDiv({ cls: "dugerior-bulgu" });
        row.createSpan({ text: (a === i ? "→ " : "← ") + (mark === "-" ? "link" : mark) + " " });
        row.createEl("button", { text: target }).onclick = () => show(target).catch(failed);
      }
    };
    const failed = () => body.setText("Map unavailable. Refresh the memory map and try again.");
    await show(ad).catch(failed);
  }
  async notAc(ad, nereden) {
    const w = this.app.workspace;
    let l = nereden?.view instanceof NotSekmesi ? nereden : w.getLeavesOfType(TUR.not)[0];
    if (!l && nereden) {
      w.setActiveLeaf(nereden);
      l = Platform.isPhone ? w.getLeaf("tab") : w.getLeaf("split", "vertical");
    }
    if (!l) l = w.getLeaf("tab");
    await l.setViewState({ type: TUR.not, active: true, state: { ad } });
    this.acikNot = ad;
    for (const y of w.getLeavesOfType(TUR.liste)) if (y.view instanceof ListeSekmesi) y.view.isaretle(ad);
    await w.revealLeaf(l);
  }
  // Adres ve anahtar cihazın kendi gizli deposunda durur; kasaya ya da ayar dosyasına yazılmaz.
  giris() {
    const t = this.app.secretStorage.getSecret(`${this.manifest.id}-kart`);
    if (!t) return null;
    const [adres, anahtar] = t.split(" ");
    return { adres, anahtar: cozOnalti(anahtar) };
  }
  girisYaz(metin) {
    const adres = /https:\/\/[^\s"']+/.exec(metin)?.[0], anahtar = /(?<![0-9a-f])[0-9a-f]{64}(?![0-9a-f])/i.exec(metin.replace(adres, " "))?.[0];
    if (!adres || !anahtar) return false;
    this.app.secretStorage.setSecret(`${this.manifest.id}-kart`, `${adres} ${anahtar}`);
    this.sonVeri = null;
    return true;
  }
  async ayarla(degisen) {
    Object.assign(this.ayar, degisen);
    if (PC) {
      const { kaynak, kopru, python, sshHost, sshPython } = this.ayar;
      this.app.saveLocalStorage("dugerior-connection", { kaynak, kopru, python, sshHost, sshPython });
    }
    await this.saveData({ listeKuruldu: this.ayar.listeKuruldu });
    this.sonVeri = null;
  }
};
var Ayarlar = class extends PluginSettingTab {
  constructor(app, eklenti) {
    super(app, eklenti);
    this.eklenti = eklenti;
  }
  display() {
    const { containerEl: k, eklenti: e } = this, a = e.ayar;
    k.empty();
    const metin = (ad, aciklama, alan, ornek) => new Setting(k).setName(ad).setDesc(aciklama).addText((t) => t.setPlaceholder(ornek).setValue(a[alan]).onChange((v) => e.ayarla({ [alan]: v.trim() })));
    if (PC) new Setting(k).setName("Memory source").addDropdown((d) => d.addOption("kapi", "ESP32 via relay").addOption("kopru", "ESP32 via local bridge").addOption("klasor", "Dugerior on this computer").setValue(a.kaynak).onChange(async (v) => {
      await e.ayarla({ kaynak: v });
      this.display();
    }));
    if (a.kaynak === "kapi") {
      const var_ = !!e.giris();
      new Setting(k).setName("Board connection").setDesc(var_ ? "Saved. Paste new credentials to replace them." : "Paste both the address and key. They stay on this device, outside your notes.").addTextArea((t) => {
        t.setPlaceholder("address\nkey").onChange((v) => {
          if (!e.girisYaz(v)) return;
          t.setValue("");
          new Notice("Board connection saved on this device.");
          this.display();
          e.hepsiniYenile();
        });
      });
    } else if (a.kaynak === "kopru") {
      metin("Bridge script", "Path to the local bridge. Its key stays beside the script.", "kopru", "~/…/dugerior_board.py");
      metin("Python", "Leave blank to detect Python.", "python", "/usr/bin/python3");
    } else {
      k.createEl("p", { text: "Uses the engine and memory folder from Dugerior setup. No notes are copied into this vault." });
    }
    new Setting(k).setName("Test connection").addButton((b) => b.setButtonText("Test").onClick(async () => {
      b.setDisabled(true);
      try {
        new Notice(`Connected · ${(await e.kaynak.noktalar()).length} notes`);
        e.hepsiniYenile();
      } catch (h) {
        new Notice(h.message, 1e4);
      }
      b.setDisabled(false);
    }));
    if (PC) {
      k.createEl("h3", { text: "Playground" });
      k.createEl("p", { text: "Local runs automatically use your GPU (NVIDIA CUDA / Apple MPS) or CPU. Prefix a command with colab or colab gpu (official Google Colab CLI), or ssh to run on a remote GPU PC." });
      metin("SSH GPU host", "Optional remote GPU host for ssh commands.", "sshHost", "user@gpu-pc");
      metin("Remote Python", "Optional Python path on the SSH host.", "sshPython", "~/.dugerior/playground/bin/python");
    }
  }
};
