/*
--
-- scp.h
--   Simple SCP client using UNAPI for MSX-DOS 2.
--   Revision 1.00
--
-- Requires SDCC and Fusion-C library to compile
-- Copyright (c) 2026 Oduvaldo Pavan Junior ( ducasp@gmail.com )
-- All rights reserved.
--
-- Redistribution and use of this source code or any derivative works, are
-- permitted provided that the following conditions are met:
--
-- 1. Redistributions of source code must retain the above copyright notice,
--    this list of conditions and the following disclaimer.
-- 2. Redistributions in binary form must reproduce the above copyright
--    notice, this list of conditions and the following disclaimer in the
--    documentation and/or other materials provided with the distribution.
-- 3. Redistributions may not be sold, nor may they be used in a commercial
--    product or activity without specific prior written permission.
-- 4. Source code of derivative works MUST be published to the public.
--
-- THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
-- "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
-- TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
-- PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
-- CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
-- EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
-- PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
-- OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
-- WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
-- OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF
-- ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
--
*/

#ifndef _SCP_HEADER_INCLUDED
#define _SCP_HEADER_INCLUDED

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../fusion-c/header/msx_fusion.h"
#include "../../fusion-c/header/io.h"
#include "../../fusion-c/header/asm.h"

const char ucBanner[] = "> MSX UNAPI SCP Client v1.00 <\r\n"
                        " (c) 2026 Oduvaldo Pavan Junior - ducasp@gmail.com\r\n\r\n";

const char ucUsage[] = "Usage (MSX-DOS 2 only):\r\n"
                       "  SCP PUT <server[:port]> <local file> <remote path> [a] [k] [p]\r\n"
                       "  SCP GET <server[:port]> <remote path> <local file> [a] [k] [p]\r\n\r\n"
                       "<server[:port]>: 192.168.0.1 or host.name (default port 22)\r\n\r\n"
                       "a: anonymous connection\r\n"
                       "k: keyboard-interactive authentication\r\n"
                       "p: public key authentication\r\n\r\n"
                       "Single file per invocation. Wildcards, recursion, seek and resume are not supported.\r\n";

#endif
