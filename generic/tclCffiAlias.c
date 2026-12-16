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

CffiResult
CffiAliasLookup(CffiInterpCtx *ipCtxP,
                const char *aliasNameP,
                int flags, /* CFFI_F_SKIP_ERROR_MESSAGES */
                CffiTypeAndAttrs **typeAttrPP,
                Tcl_Obj **fqnObjP
                )
{
    return CffiNameLookup(ipCtxP->interp,
                         &ipCtxP->scope.aliases,
                         aliasNameP,
                         "Alias",
                         flags & CFFI_F_SKIP_ERROR_MESSAGES,
                         (ClientData *)typeAttrPP,
                         fqnObjP);
}

/* Function: CffiAliasGet
 * Checks for the existence of a type definition and returns its internal form.
 *
 * Parameters:
 *   ipCtxP - Interpreter context
 *   aliasNameObj - alias name
 *   typeAttrP - pointer to structure to hold parsed information. Note this
 *               structure is *overwritten*, not merged.
 *   flags - if CFFI_F_SKIP_ERROR_MESSAGES is set, error messages
 *           are not stored in the interpreter.
 * Returns:
 * If a type definition of the specified name is found, it is stored
 * in *typeAttrP* and the function returns 1. Otherwise, the function
 * returns 0.
 */
int
CffiAliasGet(CffiInterpCtx *ipCtxP,
             Tcl_Obj *aliasNameObj,
             CffiTypeAndAttrs *typeAttrP,
             CffiFlags flags)
{
    CffiTypeAndAttrs *aliasTypeAttrP;
    const char *aliasNameP;
    CffiResult ret;
    const char *lbStr; /* Left bracket */
    char temp[CFFI_K_MAX_NAME_LENGTH+1];
    const char *message = NULL;

    aliasNameP = Tcl_GetString(aliasNameObj);
    lbStr     = strchr(aliasNameP, '[');
    if (lbStr) {
        /* array size component */
        Tcl_Size nameLen = (Tcl_Size)(lbStr - aliasNameP);
        if (nameLen >= sizeof(temp)) {
            message = "Invalid alias name.";
            goto invalid;
        }
        memmove(temp, aliasNameP, nameLen+1);
        temp[nameLen] = 0;
        aliasNameP    = temp;
    }
    ret = CffiAliasLookup(ipCtxP, aliasNameP, flags, &aliasTypeAttrP, NULL);
    if (ret == TCL_ERROR)
        return 0;


    CffiTypeAndAttrsInit(typeAttrP, aliasTypeAttrP);
    /* If an array size is specified here, override one in alias def */
    if (lbStr) {
        if (CffiTypeParseArraySize(lbStr, &typeAttrP->dataType) != TCL_OK) {
            message = "Invalid array size.";
            goto invalid;
        }
    }
    return 1;

invalid:
    (void)Tclh_ErrorInvalidValue(
        ipCtxP->interp, aliasNameObj, message);
    return 0;
}

/* Function: CffiAliasAdd
 * Adds a new alias, overwriting any existing ones.
 *
 * The alias is added in the current default scope.
 *
 * The alias must not match a base type name.
 *
 * Parameters:
 * ipCtxP - interpreter context
 * nameObj - alias to add
 * typedefObj - target type definition
 * fqnObjP - location to store the final name (qualified if necessary). May
 *    be NULL. Note its reference count must NOT be decremented by caller without
 *    incrementing.
 * Returns:
 * *TCL_OK* or *TCL_ERROR*
 */
CffiResult
CffiAliasAdd(CffiInterpCtx *ipCtxP,
             Tcl_Obj *nameObj,
             Tcl_Obj *typedefObj,
             Tcl_Obj **fqnObjP)
{
    CffiTypeAndAttrs *typeAttrsP;
    const CffiBaseTypeInfo *baseTypeInfoP;
    CffiResult ret;
    Tcl_Obj *fqnObj = NULL;

    CHECK(CffiNameSyntaxCheck(ipCtxP->interp, nameObj));
    baseTypeInfoP = CffiBaseTypeInfoGet(NULL, nameObj);
    if (baseTypeInfoP) {
        return Tclh_ErrorExists(
            ipCtxP->interp, "Type or alias", nameObj, NULL);
    }

    typeAttrsP = ckalloc(sizeof(*typeAttrsP));
    if (CffiTypeAndAttrsParse(ipCtxP,
                              typedefObj,
                              CFFI_F_TYPE_PARSE_PARAM | CFFI_F_TYPE_PARSE_RETURN
                                  | CFFI_F_TYPE_PARSE_FIELD,
                              typeAttrsP)
        != TCL_OK) {
        ckfree(typeAttrsP);
        return TCL_ERROR;
    }

    ret = CffiNameObjAdd(ipCtxP->interp,
                         &ipCtxP->scope.aliases,
                         nameObj,
                         "Alias",
                         typeAttrsP,
                         &fqnObj);

    if (ret != TCL_OK) {
        /* Only permit if definition is the same */
        CffiTypeAndAttrs *oldP;
        Tcl_Obj *oldObj;
        Tcl_Obj *newObj;
        int different;

        ret = CffiAliasLookup(ipCtxP,
                              Tcl_GetString(nameObj),
                              CFFI_F_SKIP_ERROR_MESSAGES,
                              &oldP,
                              &fqnObj);
        if (ret == TCL_OK) {
            /* TBD - maybe write a typeAttrs comparison function */
            oldObj    = CffiTypeAndAttrsUnparse(oldP);
            newObj    = CffiTypeAndAttrsUnparse(typeAttrsP);
            different = strcmp(Tcl_GetString(oldObj), Tcl_GetString(newObj));
            Tcl_DecrRefCount(oldObj);
            Tcl_DecrRefCount(newObj);
            /* If same do not generate error */
            if (different)
                ret = Tclh_ErrorExists(
                    ipCtxP->interp,
                    "Alias",
                    nameObj,
                    "Alias exists with a different definition.");
            else {
                ret = TCL_OK;
                Tcl_ResetResult(ipCtxP->interp); /* Erase recorded error */
            }
            /* NOTE - fqnObj NOT to be freed even if error returned as hash table is holding it */
        }
        else {
            /* Should not really happen that we could not add but could not find either */
            /* Stay with the reported erro */
        }
        CffiTypeAndAttrsCleanup(typeAttrsP);
        ckfree(typeAttrsP);
    }

    if (ret == TCL_OK && fqnObjP) {
        CFFI_ASSERT(fqnObj);
        *fqnObjP = fqnObj;
    }

    return ret;
}

/* Like CffiAliasAdd but with char* arguments */
CffiResult
CffiAliasAddStr(CffiInterpCtx *ipCtxP,
                const char *nameStr,
                const char *typedefStr,
                Tcl_Obj **fqnObjP)
{
    CffiResult ret;
    Tcl_Obj *nameObj;
    Tcl_Obj *typedefObj;
    nameObj = Tcl_NewStringObj(nameStr, -1);
    Tcl_IncrRefCount(nameObj);
    typedefObj = Tcl_NewStringObj(typedefStr, -1);
    Tcl_IncrRefCount(typedefObj);
    ret = CffiAliasAdd(ipCtxP, nameObj, typedefObj, fqnObjP);
    Tcl_DecrRefCount(nameObj);
    Tcl_DecrRefCount(typedefObj);
    return ret;
}

static CffiResult
CffiAliasDefineCmd(CffiInterpCtx *ipCtxP,
                  Tcl_Interp *ip,
                  int objc,
                  Tcl_Obj *const objv[])
{
    Tcl_Obj *fqnObj;
    CffiResult ret;
    CFFI_ASSERT(objc == 3 || objc == 4);

    if (objc == 4) {
        ret = CffiAliasAdd(ipCtxP, objv[2], objv[3], &fqnObj);
        if (ret == TCL_OK)
            Tcl_SetObjResult(ip, fqnObj);
    }
    else {
        /* Dup to protect list from shimmering away */
        Tcl_Obj *defsObj = Tcl_DuplicateObj(objv[2]);
        Tcl_Obj **objs;
        Tcl_Size nobjs;
        Tcl_IncrRefCount(defsObj);
        ret = Tcl_ListObjGetElements(ip, defsObj, &nobjs, &objs);
        if (ret == TCL_OK) {
            if (nobjs & 1) {
                ret = Tclh_ErrorInvalidValue(
                    ip, defsObj, "Invalid alias dictionary, missing definition for alias.");
            }
            else {
                int i;
                Tcl_Obj *resultObj = Tcl_NewListObj(nobjs / 2, NULL);
                for (i = 0; i < nobjs; i += 2) {
                    ret = CffiAliasAdd(ipCtxP, objs[i], objs[i + 1], &fqnObj);
                    if (ret != TCL_OK)
                        break;
                    Tcl_ListObjAppendElement(ip, resultObj, fqnObj);
                }
                if (ret == TCL_OK)
                    Tcl_SetObjResult(ip, resultObj);
                else
                    Tcl_DecrRefCount(resultObj);
            }
        }
        Tcl_DecrRefCount(defsObj);
    }
    return ret;
}

static CffiResult
CffiAliasBodyCmd(CffiInterpCtx *ipCtxP,
                 Tcl_Interp *ip,
                 int objc,
                 Tcl_Obj *const objv[])
{
    CffiTypeAndAttrs *typeAttrsP;

    CFFI_ASSERT(objc == 3);

    CHECK(
        CffiAliasLookup(ipCtxP, Tcl_GetString(objv[2]), 0, &typeAttrsP, NULL));

    Tcl_SetObjResult(ip, CffiTypeAndAttrsUnparse(typeAttrsP));
    return TCL_OK;
}

static CffiResult
CffiAliasListCmd(CffiInterpCtx *ipCtxP,
                    Tcl_Interp *ip,
                    int objc,
                    Tcl_Obj *const objv[])
{
    const char *pattern;
    CffiResult ret;
    Tcl_Obj *namesObj;

    /*
     * Default pattern to "*", not NULL as the latter will list all scopes
     * we only want the ones in current namespace.
     */
    pattern = objc > 2 ? Tcl_GetString(objv[2]) : "*";
    ret = CffiNameListNames(
        ipCtxP->interp, &ipCtxP->scope.aliases, pattern, &namesObj);
    if (ret == TCL_OK)
        Tcl_SetObjResult(ipCtxP->interp, namesObj);
    return ret;
}

static CffiResult
CffiAliasLoadCmd(CffiInterpCtx *ipCtxP,
                    Tcl_Interp *ip,
                    int objc,
                    Tcl_Obj *const objv[])
{
    CFFI_ASSERT(objc == 3);
    return CffiAddBuiltinAliases(ipCtxP, Tcl_GetString(objv[2]));
}

static void CffiAliasNameDeleteCallback(ClientData clientData)
{
    CffiTypeAndAttrs *typeAttrsP = (CffiTypeAndAttrs *)clientData;
    CffiTypeAndAttrsCleanup(typeAttrsP);
    ckfree(typeAttrsP);
}

static CffiResult
CffiAliasDeleteCmd(CffiInterpCtx *ipCtxP,
                    Tcl_Interp *ip,
                    int objc,
                    Tcl_Obj *const objv[])
{
    CFFI_ASSERT(objc == 3);
    return CffiNameDeleteNames(ipCtxP->interp,
                               &ipCtxP->scope.aliases,
                               Tcl_GetString(objv[2]),
                               CffiAliasNameDeleteCallback);
}

static CffiResult
CffiAliasClearCmd(CffiInterpCtx *ipCtxP,
                  Tcl_Interp *ip,
                  int objc,
                  Tcl_Obj *const objv[])
{
    CFFI_ASSERT(objc == 2);
    return CffiNameDeleteNames(ipCtxP->interp,
                               &ipCtxP->scope.aliases,
                               NULL,
                               CffiAliasNameDeleteCallback);
}

/* Called on interp deletion */
void
CffiAliasesCleanup(CffiInterpCtx *ipCtxP)
{
    CffiNameTableFinit(
        ipCtxP->interp, &ipCtxP->scope.aliases, CffiAliasNameDeleteCallback);
}

CffiResult
CffiAliasObjCmd(ClientData cdata,
                Tcl_Interp *ip,
                int objc,
                Tcl_Obj *const objv[])
{
    CffiInterpCtx *ipCtxP = (CffiInterpCtx *)cdata;
    int cmdIndex;
    static const Tclh_SubCommand subCommands[] = {
        {"clear", 0, 0, "", CffiAliasClearCmd},
        {"body", 1, 1, "ALIAS", CffiAliasBodyCmd},
        {"define", 1, 2, "(ALIASDEFS | ALIAS DEFINITION)", CffiAliasDefineCmd},
        {"delete", 1, 1, "PATTERN", CffiAliasDeleteCmd},
        {"list", 0, 1, "?PATTERN?", CffiAliasListCmd},
        {"load", 1, 1, "ALIASSET", CffiAliasLoadCmd},
        {NULL}
    };

    CHECK(Tclh_SubCommandLookup(ip, subCommands, objc, objv, &cmdIndex));
    return subCommands[cmdIndex].cmdFn(ipCtxP, ip, objc, objv);
}
