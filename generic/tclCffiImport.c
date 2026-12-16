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

/* Define a type alias. Assumes ipCtxP variable in caller context */
#define ADDTYPEALIAS(type_, alias_)                                  \
    do {                                                             \
        CffiBaseType baseType_ = CFFI_BASETYPE_FROM_CTYPE(type_);    \
        if (CffiAliasAddStr(                                         \
                ipCtxP, alias_, CFFI_BASETYPE_NAME(baseType_), NULL) \
            != TCL_OK)                                               \
            return TCL_ERROR;                                        \
    } while (0)

#define NS "::cffi::c::"

static int
CffiAddCAliases(CffiInterpCtx *ipCtxP)
{
    ADDTYPEALIAS(_Bool, NS "_Bool");
    CffiAliasAddStr(ipCtxP, NS "bool", NS "_Bool", NULL);
    ADDTYPEALIAS(size_t, NS "size_t");
    ADDTYPEALIAS(ptrdiff_t, NS "ptrdiff_t");
#ifdef _WIN32
    if (sizeof(SSIZE_T) == sizeof(int)) {
        CffiAliasAddStr(ipCtxP, NS "ssize_t", "int", NULL);
    }
    else if (sizeof(SSIZE_T) == sizeof(long)) {
        CffiAliasAddStr(ipCtxP, NS "ssize_t", "long", NULL);
    }
    else if (sizeof(SSIZE_T) == sizeof(long long)) {
        CffiAliasAddStr(ipCtxP, NS "ssize_t", "longlong", NULL);
    }
#else
    ADDTYPEALIAS(ssize_t, NS "ssize_t");
#endif
    ADDTYPEALIAS(int8_t, NS "int8_t");
    ADDTYPEALIAS(uint8_t, NS "uint8_t");
    ADDTYPEALIAS(int16_t, NS "int16_t");
    ADDTYPEALIAS(uint16_t, NS "uint16_t");
    ADDTYPEALIAS(int32_t, NS "int32_t");
    ADDTYPEALIAS(uint32_t, NS "uint32_t");
    ADDTYPEALIAS(int64_t, NS "int64_t");
    ADDTYPEALIAS(uint64_t, NS "uint64_t");

    return TCL_OK;
}

#ifdef _WIN32
static int
CffiAddWin32Aliases(CffiInterpCtx *ipCtxP)
{
    ADDTYPEALIAS(BOOL, NS "BOOL");
    ADDTYPEALIAS(BOOLEAN, NS "BOOLEAN");
    ADDTYPEALIAS(CHAR, NS "CHAR");
    ADDTYPEALIAS(BYTE, NS "BYTE");
    ADDTYPEALIAS(WORD, NS "WORD");
    ADDTYPEALIAS(DWORD, NS "DWORD");
    ADDTYPEALIAS(DWORD_PTR, NS "DWORD_PTR");
    ADDTYPEALIAS(DWORDLONG, NS "DWORDLONG");
    ADDTYPEALIAS(HALF_PTR, NS "HALF_PTR");
    ADDTYPEALIAS(INT, NS "INT");
    ADDTYPEALIAS(INT_PTR, NS "INT_PTR");
    ADDTYPEALIAS(LONG, NS "LONG");
    ADDTYPEALIAS(LONGLONG, NS "LONGLONG");
    ADDTYPEALIAS(LONG_PTR, NS "LONG_PTR");
    ADDTYPEALIAS(LPARAM, NS "LPARAM");
    ADDTYPEALIAS(LRESULT, NS "LRESULT");
    ADDTYPEALIAS(SHORT, NS "SHORT");
    ADDTYPEALIAS(SIZE_T, NS "SIZE_T");
    ADDTYPEALIAS(SSIZE_T, NS "SSIZE_T");
    ADDTYPEALIAS(UCHAR, NS "UCHAR");
    ADDTYPEALIAS(UINT, NS "UINT");
    ADDTYPEALIAS(UINT_PTR, NS "UINT_PTR");
    ADDTYPEALIAS(ULONG, NS "ULONG");
    ADDTYPEALIAS(ULONGLONG, NS "ULONGLONG");
    ADDTYPEALIAS(ULONG_PTR, NS "ULONG_PTR");
    ADDTYPEALIAS(USHORT, NS "USHORT");
    ADDTYPEALIAS(WPARAM, NS "WPARAM");

    if (CffiAliasAddStr(ipCtxP, NS "LPVOID", "pointer unsafe lasterror", NULL)
        != TCL_OK)
        return TCL_ERROR;
    if (CffiAliasAddStr(
            ipCtxP, NS "HANDLE", "pointer." NS "HANDLE lasterror", NULL)
        != TCL_OK)
        return TCL_ERROR;

    return TCL_OK;
}
#endif

static int
CffiAddPosixAliases(CffiInterpCtx *ipCtxP)
{
    /* sys/types.h */
    ADDTYPEALIAS(dev_t, NS "dev_t");
    ADDTYPEALIAS(ino_t, NS "ino_t");
    ADDTYPEALIAS(time_t, NS "time_t");
    ADDTYPEALIAS(off_t, NS "off_t");
#ifndef _WIN32
    ADDTYPEALIAS(blkcnt_t, NS "blkcnt_t");
    ADDTYPEALIAS(blksize_t, NS "blksize_t");
    ADDTYPEALIAS(clock_t, NS "clock_t");
#ifdef NOTYET
    /* MacOS Catalina does not define this. Should we keep it in? */
    ADDTYPEALIAS(clockid_t, NS "clockid_t");
#endif
    ADDTYPEALIAS(fsblkcnt_t, NS "fsblkcnt_t");
    ADDTYPEALIAS(fsfilcnt_t, NS "fsfilcnt_t");
    ADDTYPEALIAS(gid_t, NS "gid_t");
    ADDTYPEALIAS(id_t, NS "id_t");
    ADDTYPEALIAS(key_t, NS "key_t");
    ADDTYPEALIAS(mode_t, NS "mode_t");
    ADDTYPEALIAS(nlink_t, NS "nlink_t");
    ADDTYPEALIAS(pid_t, NS "pid_t");
    ADDTYPEALIAS(size_t, NS "size_t");
    ADDTYPEALIAS(ssize_t, NS "ssize_t");
    ADDTYPEALIAS(suseconds_t, NS "suseconds_t");
    ADDTYPEALIAS(uid_t, NS "uid_t");
#endif

    return TCL_OK;
}

/* Function: CffiAddBuiltinAliases
 * Adds predefined type definitions.
 *
 * Parameters:
 * ipCtxP - interpreter context containing typeAliases
 */
int
CffiAddBuiltinAliases(CffiInterpCtx *ipCtxP,  const char *platform)
{
    if (!strcmp(platform, "C"))
        return CffiAddCAliases(ipCtxP);
#ifdef _WIN32
    else if (!strcmp(platform, "win32"))
        return CffiAddWin32Aliases(ipCtxP);
#endif
    else if (!strcmp(platform, "posix"))
        return CffiAddPosixAliases(ipCtxP);
    else {
        return Tclh_ErrorInvalidValueStr(
            ipCtxP->interp, platform, "Unknown predefined alias set.");
    }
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
    return CffiAddPosixAliases(ipCtxP);
}

#ifdef _WIN32
static int CffiImportWin32Cmd(CffiInterpCtx *ipCtxP)
{
    return CffiAddWin32Aliases(ipCtxP);
}
#endif

static int CffiImportCCmd(CffiInterpCtx *ipCtxP)
{
    return CffiAddCAliases(ipCtxP);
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
#ifdef _WIN32
        {"win32", 0, 0, "", CffiImportWin32Cmd},
#endif
        {"C", 0, 0, "", CffiImportCCmd},
        {NULL}};

    CHECK(Tclh_SubCommandLookup(ip, subCommands, objc, objv, &cmdIndex));
    return subCommands[cmdIndex].cmdFn(ipCtxP);
}
