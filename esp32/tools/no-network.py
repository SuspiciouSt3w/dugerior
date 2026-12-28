#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Linux test wrapper. Deny socket creation for this command and all children."""
import ctypes as c
import errno
import os
import socket
import sys

lib = c.CDLL("libseccomp.so.2")
lib.seccomp_init.restype = c.c_void_p
ctx = c.c_void_p(lib.seccomp_init(0x7fff0000))  # SCMP_ACT_ALLOW
if not ctx:
    sys.exit("Cannot initialize seccomp")
for name in (b"socket", b"socketcall"):
    number = lib.seccomp_syscall_resolve_name(name)
    if number >= 0 and lib.seccomp_rule_add(ctx, 0x50000 | errno.EPERM, number, 0):
        sys.exit("Cannot block sockets")
if lib.seccomp_load(ctx):
    sys.exit("Cannot load network filter")
try:
    socket.socket()
except PermissionError:
    print("Socket creation blocked.", flush=True)
else:
    sys.exit("Network filter failed")
os.execvp(sys.argv[1], sys.argv[1:])
