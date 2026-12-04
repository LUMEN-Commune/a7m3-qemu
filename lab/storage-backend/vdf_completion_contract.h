#ifndef VDF_COMPLETION_CONTRACT_H
#define VDF_COMPLETION_CONTRACT_H
/* CP SHA e1b0f84e...: handler file6E126E invokes MsgAccessor+AC with
 * opcode110B and12payload bytes. Builder6F2728 copies incoming kind/version
 * through vptr10EF560+18/+24 ->6F265C/6F266E, writes length12+8.
 * This fixture accepts only native request 2001/010B/0008/0001. */
/* Extended PC lifecycle: 2001/030B/0010/0001 carries a DMM layout handle;
 * consume and validate its buffer, native Open(mode0), native Free(mode2),
 * then 2001/130B/000C/0001 + u32 status. CP file16E508/163CD4/163F40.
 * See work/touch-review/yuv-layout-option-contract.md and native ARM tests. */
#define VDF_CP_COMPLETION_KIND 0x2001u
#define VDF_CP_COMPLETION_VERSION 0x0001u
#endif
