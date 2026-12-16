/*
 * Copyright (c) 2021, Ashok P. Nadkarni
 * All rights reserved.
 *
 * See the file LICENSE for license
 */

#include "tclCffiInt.h"
#include <sys/types.h>
#include <stdbool.h>
#include <sys/stat.h>

/* Function: CffiAddBuiltinAliases
 * Adds predefined type definitions.
 *
 * Parameters:
 * ipCtxP - interpreter context containing typeAliases
 */
int
CffiAddBuiltinAliases(CffiInterpCtx *ipCtxP,  const char *platform)
{

#define ADDTYPEINDEX(alias_, existingIndex_)                              \
    do {                                                                  \
        if (CffiAliasAddStr(                                              \
                ipCtxP, alias_, CFFI_BASETYPE_NAME(existingIndex_), NULL) \
            != TCL_OK)                                                    \
            return TCL_ERROR;                                             \
    } while (0)

#define MAPINTTYPE(type_, typeIndex_)                \
    do {                                             \
        type_ val = 0;                               \
        (void)val;                                   \
        typeIndex_ = CFFI_BASETYPE_FROM_CVALUE(val); \
    } while (0)

#define ADDINTTYPE(type_, alias_)                \
    do {                                         \
        enum CffiBaseType typeIndex;             \
        MAPINTTYPE(type_, typeIndex);            \
        ADDTYPEINDEX(alias_, typeIndex);         \
    } while (0)

#define NS "::cffi::c::"

    if (!strcmp(platform, "C")) {
        ADDINTTYPE(_Bool, NS "_Bool");
        CffiAliasAddStr(ipCtxP, NS "bool", NS "_Bool", NULL);
        ADDINTTYPE(size_t, NS "size_t");
        ADDINTTYPE(ptrdiff_t, NS "ptrdiff_t");
#ifdef _WIN32
        if (sizeof(SSIZE_T) == sizeof(int)) {
            CffiAliasAddStr(ipCtxP, NS "ssize_t", "int", NULL);
        } else if (sizeof(SSIZE_T) == sizeof(long)) {
            CffiAliasAddStr(ipCtxP, NS "ssize_t", "long", NULL);
        } else if (sizeof(SSIZE_T) == sizeof(long long)) {
            CffiAliasAddStr(ipCtxP, NS "ssize_t", "longlong", NULL);
        }
#else
        ADDINTTYPE(ssize_t, NS "ssize_t");
#endif
        ADDINTTYPE(int8_t, NS "int8_t");
        ADDINTTYPE(uint8_t, NS "uint8_t");
        ADDINTTYPE(int16_t, NS "int16_t");
        ADDINTTYPE(uint16_t, NS "uint16_t");
        ADDINTTYPE(int32_t, NS "int32_t");
        ADDINTTYPE(uint32_t, NS "uint32_t");
        ADDINTTYPE(int64_t, NS "int64_t");
        ADDINTTYPE(uint64_t, NS "uint64_t");
    }
#ifdef _WIN32
    else if (!strcmp(platform, "win32")) {
        ADDINTTYPE(BOOL, NS "BOOL");
        ADDINTTYPE(BOOLEAN, NS "BOOLEAN");
        ADDINTTYPE(CHAR, NS "CHAR");
        ADDINTTYPE(BYTE, NS "BYTE");
        ADDINTTYPE(WORD, NS "WORD");
        ADDINTTYPE(DWORD, NS "DWORD");
        ADDINTTYPE(DWORD_PTR, NS "DWORD_PTR");
        ADDINTTYPE(DWORDLONG, NS "DWORDLONG");
        ADDINTTYPE(HALF_PTR, NS "HALF_PTR");
        ADDINTTYPE(INT, NS "INT");
        ADDINTTYPE(INT_PTR, NS "INT_PTR");
        ADDINTTYPE(LONG, NS "LONG");
        ADDINTTYPE(LONGLONG, NS "LONGLONG");
        ADDINTTYPE(LONG_PTR, NS "LONG_PTR");
        ADDINTTYPE(LPARAM, NS "LPARAM");
        ADDINTTYPE(LRESULT, NS "LRESULT");
        ADDINTTYPE(SHORT, NS "SHORT");
        ADDINTTYPE(SIZE_T, NS "SIZE_T");
        ADDINTTYPE(SSIZE_T, NS "SSIZE_T");
        ADDINTTYPE(UCHAR, NS "UCHAR");
        ADDINTTYPE(UINT, NS "UINT");
        ADDINTTYPE(UINT_PTR, NS "UINT_PTR");
        ADDINTTYPE(ULONG, NS "ULONG");
        ADDINTTYPE(ULONGLONG, NS "ULONGLONG");
        ADDINTTYPE(ULONG_PTR, NS "ULONG_PTR");
        ADDINTTYPE(USHORT, NS "USHORT");
        ADDINTTYPE(WPARAM, NS "WPARAM");

        if (CffiAliasAddStr(ipCtxP, NS "LPVOID", "pointer unsafe lasterror", NULL) != TCL_OK)
            return TCL_ERROR;
        if (CffiAliasAddStr(ipCtxP, NS "HANDLE", "pointer." NS "HANDLE lasterror", NULL) != TCL_OK)
            return TCL_ERROR;
    }
#endif
    else if (!strcmp(platform, "posix")) {
        /* sys/types.h */
        ADDINTTYPE(dev_t, NS "dev_t");
        ADDINTTYPE(ino_t, NS "ino_t");
        ADDINTTYPE(time_t, NS "time_t");
        ADDINTTYPE(off_t, NS "off_t");
#ifndef _WIN32
        ADDINTTYPE(blkcnt_t, NS "blkcnt_t");
        ADDINTTYPE(blksize_t, NS "blksize_t");
        ADDINTTYPE(clock_t, NS "clock_t");
#ifdef NOTYET
        /* MacOS Catalina does not define this. Should we keep it in? */
        ADDINTTYPE(clockid_t, NS "clockid_t");
#endif
        ADDINTTYPE(fsblkcnt_t, NS "fsblkcnt_t");
        ADDINTTYPE(fsfilcnt_t, NS "fsfilcnt_t");
        ADDINTTYPE(gid_t, NS "gid_t");
        ADDINTTYPE(id_t, NS "id_t");
        ADDINTTYPE(key_t, NS "key_t");
        ADDINTTYPE(mode_t, NS "mode_t");
        ADDINTTYPE(nlink_t, NS "nlink_t");
        ADDINTTYPE(pid_t, NS "pid_t");
        ADDINTTYPE(size_t, NS "size_t");
        ADDINTTYPE(ssize_t, NS "ssize_t");
        ADDINTTYPE(suseconds_t, NS "suseconds_t");
        ADDINTTYPE(uid_t, NS "uid_t");
#endif
    }
    else {
        return Tclh_ErrorInvalidValueStr(
            ipCtxP->interp, platform, "Unknown predefined alias set.");
    }

    return TCL_OK;
}

#ifdef _WIN32
#define stat __stat64
#endif
typedef struct {
    const char *name; /* Field name as written in POSIX */
    size_t offset;    /* Byte offset from start of the struct */
    size_t size;      /* sizeof the field */
    enum CffiBaseType baseType;
} FieldInfo;

static int
FieldOffsetCmp(const void *a, const void *b)
{
    const FieldInfo *fiaP = (const FieldInfo *)a;
    const FieldInfo *fibP = (const FieldInfo *)b;

    if (fiaP->offset != fibP->offset)
        return fiaP->offset < fibP->offset ? -1 : 1;

    /* Equality impossible without aliasing. Leave it to caller to detect
     */
    return strcmp(fiaP->name, fibP->name);
}

static size_t
AddPadFields(Tcl_Obj *defObj, size_t currentSize, size_t fieldOffset)
{
    CFFI_ASSERT(currentSize <= fieldOffset);
    size_t padLen = (fieldOffset - currentSize);
    if (padLen > 0) {
        Tcl_ListObjAppendElement(
            NULL, defObj, Tcl_ObjPrintf("pad%u", (unsigned int)currentSize));
        Tcl_ListObjAppendElement(
            NULL, defObj, Tcl_ObjPrintf("uchar[%u]", (unsigned int)padLen));
    }
    return padLen;
}

/* Function: CffiAddUnixStructs
 * Creates Unix-specific definitions for types like stat
 *
 * Parameters:
 * ipCtxP - interpreter context
 *
 * Returns:
 * A Tcl return code.
 */
static int
CffiAddUnixStructs(CffiInterpCtx *ipCtxP)
{
#define FIELD_SIZE(structType_, fieldName_) \
    sizeof(((structType_ *)0)->fieldName_)
#define FIELD_DEF(structType_, fieldName_)                           \
    {                                                                \
        #fieldName_, offsetof(structType_, fieldName_),              \
            FIELD_SIZE(structType_, fieldName_),                     \
            CFFI_BASETYPE_FROM_CVALUE(((structType_ *)0)->fieldName_) \
    }

    static FieldInfo statFields[] = {
        FIELD_DEF(struct stat, st_dev),
        FIELD_DEF(struct stat, st_ino),
        FIELD_DEF(struct stat, st_mode),
        FIELD_DEF(struct stat, st_nlink),
        FIELD_DEF(struct stat, st_uid),
        FIELD_DEF(struct stat, st_gid),
        FIELD_DEF(struct stat, st_rdev),
        FIELD_DEF(struct stat, st_size),
#ifdef WIN32
        FIELD_DEF(struct stat, st_atime),
        FIELD_DEF(struct stat, st_mtime),
        FIELD_DEF(struct stat, st_ctime),
#else
        FIELD_DEF(struct stat, st_atim.tv_sec),
        FIELD_DEF(struct stat, st_atim.tv_nsec),
        FIELD_DEF(struct stat, st_mtim.tv_sec),
        FIELD_DEF(struct stat, st_mtim.tv_nsec),
        FIELD_DEF(struct stat, st_ctim.tv_sec),
        FIELD_DEF(struct stat, st_ctim.tv_nsec),
        FIELD_DEF(struct stat, st_blksize),
        FIELD_DEF(struct stat, st_blocks),
#endif
    };

    size_t nFields = sizeof(statFields) / sizeof(statFields[0]);
    FieldInfo *sortedFieldsP =
        Tclh_LifoPushFrame(&ipCtxP->memlifo, sizeof(statFields));
    memmove(sortedFieldsP, statFields, sizeof(statFields));
    qsort(sortedFieldsP, nFields, sizeof(sortedFieldsP[0]), FieldOffsetCmp);

    Tcl_Obj *cmdNameObj = Tcl_NewStringObj(CFFI_NAMESPACE "::c::stat", -1);
    Tcl_IncrRefCount(cmdNameObj);
    Tcl_Obj *defObj = Tcl_NewListObj(0, NULL);
    Tcl_IncrRefCount(defObj);
    CffiStruct *structP;
    CffiBaseType baseType;

    Tcl_ListObjAppendElement(
        NULL, defObj, Tcl_NewStringObj(sortedFieldsP[0].name, -1));
    baseType = sortedFieldsP[0].baseType;
    Tcl_ListObjAppendElement(
        NULL, defObj, Tcl_NewStringObj(CFFI_BASETYPE_NAME(baseType), -1));
    size_t sizeSoFar = sortedFieldsP[0].size;
    for (size_t i = 1; i < nFields; ++i) {
	/* Add padding after previous field if needed */
        CFFI_ASSERT(sortedFieldsP[i].offset >= sizeSoFar);
        sizeSoFar += AddPadFields(defObj, sizeSoFar, sortedFieldsP[i].offset);
        sizeSoFar += sortedFieldsP[i].size;
        Tcl_ListObjAppendElement(
            NULL, defObj, Tcl_NewStringObj(sortedFieldsP[i].name, -1));
        baseType = sortedFieldsP[i].baseType;
        Tcl_ListObjAppendElement(
            NULL, defObj, Tcl_NewStringObj(CFFI_BASETYPE_NAME(baseType), -1));
    }

    /* Trailing pad */
    CFFI_ASSERT(sizeSoFar <= sizeof(struct stat));
    sizeSoFar += AddPadFields(defObj, sizeSoFar, sizeof(struct stat));

    int ret = CffiStructParse(
        ipCtxP, cmdNameObj, defObj, NULL, CFFI_K_TYPE_STRUCT, 0, &structP);
    if (ret == TCL_OK) {
        ret = CffiCmdFromStructOrUnion(
            ipCtxP, structP, CFFI_K_TYPE_STRUCT, cmdNameObj);
	if (ret != TCL_OK) {
            CffiStructUnref(structP);
        }
    }
    Tcl_DecrRefCount(defObj);
    Tcl_DecrRefCount(cmdNameObj);
    Tclh_LifoPopFrame(&ipCtxP->memlifo);
    return ret;
}
static CffiResult
CffiAliasXxxCmd(CffiInterpCtx *ipCtxP,
                    Tcl_Interp *ip,
                    int objc,
                    Tcl_Obj *const objv[])
{
    return CffiAddUnixStructs(ipCtxP);
}

static int CffiImportPosixCmd(CffiInterpCtx *ipCtxP)
{
    return CffiAddBuiltinAliases(ipCtxP, "posix");
}

static int CffiImportWin32Cmd(CffiInterpCtx *ipCtxP)
{
    return CffiAddBuiltinAliases(ipCtxP, "win32");
}

static int CffiImportCCmd(CffiInterpCtx *ipCtxP)
{
    return CffiAddBuiltinAliases(ipCtxP, "C");
}

CffiResult
CffiImportObjCmd(ClientData cdata,
                 Tcl_Interp *ip,
                 int objc,
                 Tcl_Obj *const objv[])
{
    CffiInterpCtx *ipCtxP = (CffiInterpCtx *)cdata;
    int cmdIndex;
    static const Tclh_SubCommand subCommands[] = {
        {"posix", 0, 0, "", CffiImportPosixCmd},
        {"win32", 0, 0, "", CffiImportWin32Cmd},
        {"C", 0, 0, "", CffiImportCCmd},
        {NULL}
    };

    CHECK(Tclh_SubCommandLookup(ip, subCommands, objc, objv, &cmdIndex));
    return subCommands[cmdIndex].cmdFn(ipCtxP);
}
