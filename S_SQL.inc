/*
S_SQL is a Pawn-based library designed to help SA:MP developers build and execute SQL queries more easily, in a more structured way, and more efficiently.

Version             : 0.0.3
Github Repository   : https://github.com/syahbiCH/S_SQL

S_SQL
- Query Formatting System
  - Built-In Function
    - SQL_Insert
    - SQL_Select
    - SQL_Update
    - SQL_Delete
  - Useful function to make your own Query Format
    - S_SQL_FormatQueryTo
    - S_SQL_FormatQuery
    - S_SQL_Run
    - S_SQL_RegisterFormatString
    - S_SQL_RegisterFormatInt
  - Directive Format
    - IfStringHasValue
    - Table
    - EnterInt
    - EnterString
    - EnterUnsigned
    - DataUpdateFormat
    - ConditionFormat
    - ColumnListFormat
    - InsertFormat
  - Conditional Logic
    - S_SQL_CONDITION_AND
    - S_SQL_CONDITION_OR
- Query Chain Format
  - Prefix
    - S_SQL
  - Function
    - Table
    - Select
    - Update
    - Insert
    - Delete
    - Where
    - AndWhere
    - OrWhere
    - OrderBy
    - Limit
    - Offset
  - Conditional Logic Symbol
    - SQL_EQUAL         = "="
    - SQL_NOT_EQUAL     = "!="
    - SQL_GREATER       = ">"
    - SQL_GREATER_EQUAL = ">="
    - SQL_LESS          = "<"
    - SQL_LESS_EQUAL    = "<="
    - SQL_LIKE          = "LIKE"
  - Usage Examples
    - S_SQL.Table("account").Select("*").Where("id",SQL_EQUAL,"1").Limit(5); = SELECT * FROM `account` WHERE `account`.`id`='1' LIMIT 5
    - S_SQL.Table("account").Update("name","David").Update("level","1").Where("id",SQL_EQUAL,"1").OrWhere("staff",SQL_EQUAL,"1").Limit(1); = UPDATE `account` SET `account`.`name`='David',`account`.`level`='1' WHERE `account`.`id`='1' OR `account`.`staff`='1' LIMIT 1
      Note: You can use it without any sequential order, example: 
      S_SQL.Limit(5).Where("id",SQL_EQUAL,"1").Select("*").Table("account"); = SELECT * FROM `account` WHERE `account`.`id`='1' LIMIT 5
*/

#if !defined _PawnPlus_included
    #error "[S_SQL] Need PawnPlus included before including S_SQL's library."
#endif
#if !defined mysql_included
    #error "[S_SQL] Need a_mysql included before including S_SQL's library."
#endif
#if !defined _INC_S_SQL
#define _INC_S_SQL

#if defined _INC_y_malloc
    #if !defined YSI_NO_HEAP_MALLOC
        #error "[S_SQL] Include S_SQL sebelum library YSI, atau define YSI_NO_HEAP_MALLOC di paling atas script."
    #endif
#endif
#if !defined YSI_NO_HEAP_MALLOC
    #define YSI_NO_HEAP_MALLOC
#endif

#pragma dynamic 65536

#if !defined S_SQL_QUERY_TIMEOUT_MS
#define S_SQL_QUERY_TIMEOUT_MS (10000)
#endif

#if !defined SQL_CONNECTION
    #error "[S_SQL] Please define your SQL handler variable, use #define SQL_CONNECTION YOUR_HANDLER_VARIABLE"
#endif

#if !defined S_SQL_UNDEFINED_INT
    #define S_SQL_UNDEFINED_INT cellmin
#endif

#define SQL_TOKEN_SIZE          (256)
#define SQL_ESCAPED_SIZE        (512)
#define SQL_LIST_SIZE           (2048)
#define SQL_QUERY_SIZE          (4096)

#define S_SQL_MAX_FORMATS        (32)
#define S_SQL_FORMAT_NAME_SIZE   (48)
#define S_SQL_FORMAT_VALUE_SIZE  (256)

enum E_SQL_CONDITION {
    S_SQL_CONDITION_AND,
    S_SQL_CONDITION_OR
}

new g_S_SQL_FormatNames[S_SQL_MAX_FORMATS][S_SQL_FORMAT_NAME_SIZE];
new g_S_SQL_FormatStrings[S_SQL_MAX_FORMATS][S_SQL_FORMAT_VALUE_SIZE];
new g_S_SQL_FormatInts[S_SQL_MAX_FORMATS];
new g_S_SQL_FormatIsInt[S_SQL_MAX_FORMATS];
new g_S_SQL_FormatCount;
new g_S_SQL_TplTable[S_SQL_FORMAT_VALUE_SIZE];
new bool:g_S_SQL_TplHasTable;
new bool:g_S_SQL_TplError;
new bool:g_S_SQL_ParseError;
new bool:g_S_SQL_RegError;

forward S_SQL_AQDone(th);
public S_SQL_AQDone(th)
{
    new Handle:th2 = Handle:th;
    new bool:ok = true;
    new err = mysql_errno(SQL_CONNECTION);
    if(err)
    {
        ok = false;
        printf("[S_SQL] Query gagal dijalankan (mysql errno %d).", err);
    }
    if(handle_linked(th2)) task_set_result(Task:handle_get(th2), ok ? 1 : 0);
    handle_release(th2);
    return 1;
}

stock Task:S_SQL_Query(MySQL:handle, const query[], bool:parallel = false)
{
    new Task:t = task_new();
    new Handle:th = handle_new(t, .weak = true);
    new bool:queued;
    if(parallel) queued = mysql_pquery(handle, query, "S_SQL_AQDone", "d", _:th);
    else queued = mysql_tquery(handle, query, "S_SQL_AQDone", "d", _:th);
    if(queued)
    {
        handle_acquire(th);
        task_set_error_ms(t, amx_err_exit, S_SQL_QUERY_TIMEOUT_MS);
    }
    else
    {
        printf("[S_SQL] Query gagal diantrekan (handle tidak valid?): %s", query);
        task_set_error_ms(t, amx_err_exit, 0);
    }
    return t;
}

stock bool:S_SQL_Cat(dest[], size, const src[])
{
    if(size <= 0 || strlen(dest) + strlen(src) >= size)
    {
        g_S_SQL_TplError = true;
        return false;
    }
    strcat(dest, src, size);
    return true;
}

stock bool:SQL_IsValidQualified(const text[])
{
    new segmentLen = 0, dots = 0;
    for(new i = 0; text[i] != '\0'; i++)
    {
        new c = text[i];
        if(c == '.')
        {
            if(segmentLen == 0 || ++dots > 1) return false;
            segmentLen = 0;
        }
        else if((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_')
        {
            segmentLen++;
        }
        else return false;
    }
    return segmentLen > 0;
}

stock SQL_NextSimpleField(const input[], &pos, output[], size)
{
    while(input[pos] == ' ') pos++;
    new start = pos;
    while(input[pos] != '\0' && input[pos] != ',') pos++;
    new len = pos - start;
    while(len > 0 && input[start + len - 1] == ' ') len--;
    if(len >= size)
    {
        len = size - 1;
        g_S_SQL_TplError = true;
    }
    for(new i = 0; i < len; i++) output[i] = input[start + i];
    output[len] = '\0';
    if(input[pos] == ',') pos++;
    return len;
}

stock SQL_NextValueField(const input[], &pos, output[], size, &quoted)
{
    if(size <= 0) { g_S_SQL_ParseError = true; return 0; }
    while(input[pos] == ' ') pos++;
    new len = 0, bool:inQuote = false;
    quoted = 0;
    while(input[pos] != '\0')
    {
        new ch = input[pos];
        if(inQuote)
        {
            if(ch == '\\' && input[pos + 1] != '\0')
            {
                pos++;
                if(len < size - 1) output[len++] = input[pos];
                else g_S_SQL_ParseError = true;
            }
            else if(ch == '\'')
            {
                inQuote = false;
                quoted = 1;
            }
            else if(len < size - 1) output[len++] = ch;
            else g_S_SQL_ParseError = true;
        }
        else
        {
            if(ch == '\\' && input[pos + 1] != '\0' && (input[pos + 1] == ',' || input[pos + 1] == '\'' || input[pos + 1] == '\\' || input[pos + 1] == '"' || input[pos + 1] == 'n' || input[pos + 1] == 'r' || input[pos + 1] == 't'))
            {
                pos++;
                new ec = input[pos];
                if(ec == 'n') ec = '\n';
                else if(ec == 'r') ec = '\r';
                else if(ec == 't') ec = '\t';
                if(len < size - 1) output[len++] = ec;
                else g_S_SQL_ParseError = true;
            }
            else if(ch == '\'')
            {
                inQuote = true;
                quoted = 1;
            }
            else if(ch == ',') break;
            else if(len < size - 1) output[len++] = ch;
            else g_S_SQL_ParseError = true;
        }
        pos++;
    }
    if(inQuote) g_S_SQL_ParseError = true;
    if(!quoted) while(len > 0 && output[len - 1] == ' ') len--;
    output[len] = '\0';
    if(input[pos] == ',') pos++;
    return len;
}

stock SQL_AppendQualified(dest[], size, const text[])
{
    if(!strcmp(text, "*"))
    {
        S_SQL_Cat(dest, size, "*");
        return;
    }
    new tmp[SQL_TOKEN_SIZE + 8];
    new dot = strfind(text, ".", false);
    if(dot == -1)
    {
        format(tmp, sizeof tmp, "`%s`", text);
        S_SQL_Cat(dest, size, tmp);
        return;
    }
    new left[SQL_TOKEN_SIZE], right[SQL_TOKEN_SIZE];
    for(new i = 0; i < dot && i < sizeof left - 1; i++) left[i] = text[i];
    left[dot < sizeof left ? dot : sizeof left - 1] = '\0';
    new j = 0;
    for(new i = dot + 1; text[i] != '\0' && j < sizeof right - 1; i++) right[j++] = text[i];
    right[j] = '\0';
    format(tmp, sizeof tmp, "`%s`.`%s`", left, right);
    S_SQL_Cat(dest, size, tmp);
}

stock bool:SQL_AppendValue(dest[], size, const token[], quoted)
{
    if(!quoted && !strcmp(token, "NULL", true))
    {
        return S_SQL_Cat(dest, size, "NULL");
    }
    new escaped[SQL_ESCAPED_SIZE];
    if(mysql_escape_string(token, escaped, sizeof escaped, SQL_CONNECTION) < 0)
    {
        printf("[S_SQL] mysql_escape_string gagal untuk value '%s' (handle koneksi belum terhubung?).", token);
        return false;
    }
    new currentLen = strlen(dest);
    new escapedLen = strlen(escaped);
    if(size <= 0 || currentLen + escapedLen + 2 >= size) return false;
    strcat(dest, "'", size);
    strcat(dest, escaped, size);
    strcat(dest, "'", size);
    return true;
}

stock bool:S_SQL_EscapeValue(dest[], size, const raw[])
{
    if(size < 1) return false;
    new tmp[1024];
    if(mysql_escape_string(raw, tmp, sizeof tmp, SQL_CONNECTION) < 0) return false;
    new len = 0;
    for(new i = 0; tmp[i] != '\0'; i++)
    {
        if(tmp[i] == ',')
        {
            if(len >= size - 1) return false;
            dest[len++] = '\\';
        }
        if(len >= size - 1) return false;
        dest[len++] = tmp[i];
    }
    dest[len] = '\0';
    return true;
}

stock bool:SQL_Format(dest[], size, const raw[])
{
    return S_SQL_EscapeValue(dest, size, raw);
}

stock S_SQL_CopyText(dest[], size, const src[])
{
    new i = 0;
    while(src[i] != '\0' && i < size - 1)
    {
        dest[i] = src[i]; i++;
    }
    dest[i] = '\0';
    return i;
}

stock S_SQL_StripAngleBrackets(text[], size)
{
    if(!text[0]) return 0;
    if(text[0] == '<')
    {
        new tmp[96];
        new k = 0;
        for(new i = 1; text[i] != '\0' && k < sizeof tmp - 1; i++) tmp[k++] = text[i];
        tmp[k] = '\0';
        S_SQL_CopyText(text, size, tmp);
    }
    new len = strlen(text);
    if(len > 0 && text[len - 1] == '>') text[len - 1] = '\0';
    return 1;
}

stock S_SQL_FindFormat(const saveAs[])
{
    new key[96], start = 0, end = strlen(saveAs);
    while(saveAs[start] == ' ') start++;
    while(end > start && saveAs[end - 1] == ' ') end--;
    new k = 0;
    for(new i = start; i < end && k < sizeof key - 1; i++) key[k++] = saveAs[i];
    key[k] = '\0';
    for(new i = 0; i < g_S_SQL_FormatCount; i++)
    {
        if(!strcmp(g_S_SQL_FormatNames[i], key, true)) return i;
    }
    return -1;
}

stock bool:S_SQL_ClearRegisteredFormats()
{
    g_S_SQL_FormatCount = 0;
    g_S_SQL_RegError = false;
    return true;
}

stock bool:S_SQL_RegisterFormatString(const value[], const saveAs[])
{
    if(!saveAs[0]) return false;
    if(strlen(value) >= S_SQL_FORMAT_VALUE_SIZE)
    {
        g_S_SQL_RegError = true;
        printf("[S_SQL] Value untuk '%s' terlalu panjang (maks %d karakter), query dibatalkan.", saveAs, S_SQL_FORMAT_VALUE_SIZE - 1);
        return false;
    }
    new idx = S_SQL_FindFormat(saveAs);
    if(idx == -1)
    {
        if(g_S_SQL_FormatCount >= S_SQL_MAX_FORMATS)
        {
            g_S_SQL_RegError = true;
            return false;
        }
        idx = g_S_SQL_FormatCount++;
    }
    S_SQL_CopyText(g_S_SQL_FormatNames[idx], sizeof g_S_SQL_FormatNames[], saveAs);
    S_SQL_CopyText(g_S_SQL_FormatStrings[idx], sizeof g_S_SQL_FormatStrings[], value);
    g_S_SQL_FormatIsInt[idx] = 0;
    g_S_SQL_FormatInts[idx] = 0;
    return true;
}

stock bool:S_SQL_RegisterFormatInt(value, const saveAs[])
{
    if(!saveAs[0]) return false;
    new idx = S_SQL_FindFormat(saveAs);
    if(idx == -1)
    {
        if(g_S_SQL_FormatCount >= S_SQL_MAX_FORMATS)
        {
            g_S_SQL_RegError = true;
            return false;
        }
        idx = g_S_SQL_FormatCount++;
    }
    S_SQL_CopyText(g_S_SQL_FormatNames[idx], sizeof g_S_SQL_FormatNames[], saveAs);
    g_S_SQL_FormatStrings[idx][0] = '\0';
    g_S_SQL_FormatIsInt[idx] = 1;
    g_S_SQL_FormatInts[idx] = value;
    return true;
}

stock bool:S_SQL_GetFormatString(const saveAs[], dest[], size)
{
    new idx = S_SQL_FindFormat(saveAs);
    if(idx == -1 || g_S_SQL_FormatIsInt[idx]) return false;
    S_SQL_CopyText(dest, size, g_S_SQL_FormatStrings[idx]);
    return true;
}

stock bool:S_SQL_GetFormatInt(const saveAs[], &value)
{
    new idx = S_SQL_FindFormat(saveAs);
    if(idx == -1 || !g_S_SQL_FormatIsInt[idx]) return false;
    value = g_S_SQL_FormatInts[idx];
    return true;
}

stock S_SQL_TplAppendChar(dest[], size, &len, ch)
{
    if(size <= 0 || len >= size - 1)
    {
        g_S_SQL_TplError = true;
        return 0;
    }
    dest[len++] = ch;
    dest[len] = '\0';
    return 1;
}

stock S_SQL_TplAppendText(dest[], size, &len, const text[])
{
    for(new i = 0; text[i] != '\0'; i++)
    {
        if(!S_SQL_TplAppendChar(dest, size, len, text[i])) return 0;
    }
    return 1;
}

stock S_SQL_FindCharInRange(const text[], start, end, ch)
{
    for(new i = start; i < end; i++) if(text[i] == ch) return i;
    return -1;
}

stock S_SQL_ExtractRange(const text[], start, end, dest[], size)
{
    new n = end - start;
    if(n < 0) n = 0;
    if(n >= size)
    {
        n = size - 1;
        g_S_SQL_TplError = true;
    }
    for(new i = 0; i < n; i++) dest[i] = text[start + i];
    dest[n] = '\0';
    return n;
}

stock S_SQL_FirstFormatAlias(const args[], dest[], size)
{
    new end = strfind(args, ",", false);
    if(end == -1) end = strlen(args);
    new start = 0;
    while(args[start] == ' ') start++;
    while(end > start && args[end - 1] == ' ') end--;
    return S_SQL_ExtractRange(args, start, end, dest, size);
}

stock S_SQL_FindMatchingBrace(const tpl[], start, end)
{
    new depth = 0;
    for(new i = start; i < end; i++)
    {
        if(tpl[i] == '{') depth++;
        else if(tpl[i] == '}')
        {
            if(--depth == 0) return i;
        }
    }
    return -1;
}

stock S_SQL_TplBuildPairs(dest[], size, &len, const args[], mode)
{
    new c1 = strfind(args, ",", false);
    if(c1 == -1)
    {
        g_S_SQL_TplError = true;
        return;
    }
    new c2 = -1;
    if(mode == 1)
    {
        c2 = strfind(args, ",", false, c1 + 1);
        if(c2 == -1)
        {
            g_S_SQL_TplError = true;
            return;
        }
    }
    new cols[S_SQL_FORMAT_VALUE_SIZE], vals[S_SQL_FORMAT_VALUE_SIZE], condType;
    new colAlias[S_SQL_FORMAT_NAME_SIZE], valAlias[S_SQL_FORMAT_NAME_SIZE], typeAlias[S_SQL_FORMAT_NAME_SIZE], opAlias[S_SQL_FORMAT_NAME_SIZE];
    S_SQL_ExtractRange(args, 0, c1, colAlias, sizeof colAlias);
    if(mode == 1)
    {
        S_SQL_ExtractRange(args, c1 + 1, c2, valAlias, sizeof valAlias);
        new c3 = strfind(args, ",", false, c2 + 1);
        if(c3 == -1)
        {
            S_SQL_ExtractRange(args, c2 + 1, strlen(args), typeAlias, sizeof typeAlias);
            opAlias[0] = '\0';
        }
        else
        {
            S_SQL_ExtractRange(args, c2 + 1, c3, typeAlias, sizeof typeAlias);
            S_SQL_ExtractRange(args, c3 + 1, strlen(args), opAlias, sizeof opAlias);
        }
    }
    else S_SQL_ExtractRange(args, c1 + 1, strlen(args), valAlias, sizeof valAlias);
    if(g_S_SQL_TplError) return;
    if(!S_SQL_GetFormatString(colAlias, cols, sizeof cols) || !S_SQL_GetFormatString(valAlias, vals, sizeof vals))
    {
        g_S_SQL_TplError = true;
        printf("[S_SQL_FormatQuery] Alias tidak terdaftar: %s / %s", colAlias, valAlias);
        return;
    }
    if(mode == 1 && !S_SQL_GetFormatInt(typeAlias, condType)) condType = _:S_SQL_CONDITION_AND;
    new opStr[16] = "=";
    new opList[16][8];
    new opCount = 0;
    if(mode == 1 && opAlias[0])
    {
        new opVal[256];
        if(!S_SQL_GetFormatString(opAlias, opVal, sizeof opVal))
        {
            g_S_SQL_TplError = true;
            printf("[S_SQL_FormatQuery] Alias operator tidak terdaftar: %s", opAlias);
            return;
        }
        new opos = 0;
        while(opVal[opos] != '\0')
        {
            if(opCount >= 16)
            {
                g_S_SQL_TplError = true;
                printf("[S_SQL_FormatQuery] Daftar operator melebihi 16 kondisi.");
                return;
            }
            new oneOp[8];
            SQL_NextSimpleField(opVal, opos, oneOp, sizeof oneOp);
            if(g_S_SQL_TplError) return;
            if(strcmp(oneOp, "=", true) && strcmp(oneOp, "!=", true) && strcmp(oneOp, "<>", true) && strcmp(oneOp, ">", true) && strcmp(oneOp, "<", true) && strcmp(oneOp, ">=", true) && strcmp(oneOp, "<=", true) && strcmp(oneOp, "LIKE", true))
            {
                g_S_SQL_TplError = true;
                printf("[S_SQL_FormatQuery] Operator kondisi tidak valid: %s", oneOp);
                return;
            }
            S_SQL_CopyText(opList[opCount], sizeof opList[], oneOp);
            opCount++;
        }
        if(opCount > 0) S_SQL_CopyText(opStr, sizeof opStr, opList[0]);
    }
    new colTotal = 0;
    if(mode == 2)
    {
        new tpos = 0;
        while(cols[tpos] != '\0')
        {
            new tcol[SQL_TOKEN_SIZE];
            SQL_NextSimpleField(cols, tpos, tcol, sizeof tcol);
            if(g_S_SQL_TplError || !SQL_IsValidQualified(tcol))
            {
                g_S_SQL_TplError = true;
                return;
            }
            colTotal++;
        }
        if(!colTotal)
        {
            g_S_SQL_TplError = true;
            return;
        }
    }
    new segment[SQL_LIST_SIZE] = "";
    new valSeg[SQL_LIST_SIZE] = "";
    new cpos = 0, vpos = 0, count = 0;
    while(cols[cpos] != '\0')
    {
        while(vals[vpos] == ' ') vpos++;
        if(vals[vpos] == '\0')
        {
            g_S_SQL_TplError = true;
            return;
        }
        new col[SQL_TOKEN_SIZE], token[SQL_TOKEN_SIZE], quoted;
        SQL_NextSimpleField(cols, cpos, col, sizeof col);
        if(g_S_SQL_TplError || !SQL_IsValidQualified(col))
        {
            g_S_SQL_TplError = true;
            return;
        }
        if(mode == 2 && count == colTotal - 1)
        {
            while(vals[vpos] == ' ') vpos++;
            if(vals[vpos] == '\'')
            {
                SQL_NextValueField(vals, vpos, token, sizeof token, quoted);
                if(g_S_SQL_ParseError) { g_S_SQL_TplError = true; return; }
            }
            else
            {
                new tlen = 0;
                while(vals[vpos] != '\0' && tlen < sizeof token - 1)
                {
                    if(vals[vpos] == '\\' && vals[vpos + 1] != '\0' && (vals[vpos + 1] == ',' || vals[vpos + 1] == '\'' || vals[vpos + 1] == '\\' || vals[vpos + 1] == '"' || vals[vpos + 1] == 'n' || vals[vpos + 1] == 'r' || vals[vpos + 1] == 't')) vpos++;
                    new ec = vals[vpos];
                    if(ec == 'n') ec = '\n';
                    else if(ec == 'r') ec = '\r';
                    else if(ec == 't') ec = '\t';
                    token[tlen++] = ec;
                    vpos++;
                }
                token[tlen] = '\0';
                if(vals[vpos] != '\0')
                {
                    g_S_SQL_TplError = true;
                    return;
                }
                while(tlen > 0 && token[tlen - 1] == ' ') token[--tlen] = '\0';
                quoted = 0;
            }
        }
        else
        {
            SQL_NextValueField(vals, vpos, token, sizeof token, quoted);
            if(g_S_SQL_ParseError) { g_S_SQL_TplError = true; return; }
        }
        if(count)
        {
            if(mode == 1)
            {
                if(condType == _:S_SQL_CONDITION_OR) S_SQL_Cat(segment, sizeof segment, " OR ");
                else S_SQL_Cat(segment, sizeof segment, " AND ");
            }
            else
            {
                S_SQL_Cat(segment, sizeof segment, ",");
                if(mode == 2) S_SQL_Cat(valSeg, sizeof valSeg, ",");
            }
            if(g_S_SQL_TplError) return;
        }
        new piece[SQL_TOKEN_SIZE * 2 + 8] = "";
        if(mode != 2 && g_S_SQL_TplHasTable && strfind(col, ".", false) == -1)
            format(piece, sizeof piece, "`%s`.`%s`", g_S_SQL_TplTable, col);
        else
            SQL_AppendQualified(piece, sizeof piece, col);
        S_SQL_Cat(segment, sizeof segment, piece);
        if(g_S_SQL_TplError) return;
        if(mode == 2)
        {
            if(!SQL_AppendValue(valSeg, sizeof valSeg, token, quoted))
            {
                g_S_SQL_TplError = true;
                return;
            }
        }
        else if(mode == 0)
        {
            S_SQL_Cat(segment, sizeof segment, "=");
            if(g_S_SQL_TplError || !SQL_AppendValue(segment, sizeof segment, token, quoted))
            {
                g_S_SQL_TplError = true;
                return;
            }
        }
        else
        {
            new curOp[16];
            if(opCount > 1)
            {
                if(count >= opCount)
                {
                    g_S_SQL_TplError = true;
                    printf("[S_SQL_FormatQuery] Operator kondisi kurang dari jumlah kondisi.");
                    return;
                }
                S_SQL_CopyText(curOp, sizeof curOp, opList[count]);
            }
            else S_SQL_CopyText(curOp, sizeof curOp, opStr);
            if(!quoted && !strcmp(token, "NULL", true))
            {
                if(!strcmp(curOp, "!=", true) || !strcmp(curOp, "<>", true)) S_SQL_Cat(segment, sizeof segment, " IS NOT NULL");
                else if(!strcmp(curOp, "=", true)) S_SQL_Cat(segment, sizeof segment, " IS NULL");
                else { S_SQL_Cat(segment, sizeof segment, curOp); S_SQL_Cat(segment, sizeof segment, "NULL"); }
                if(g_S_SQL_TplError) return;
            }
            else
            {
                if(!strcmp(curOp, "LIKE", true)) S_SQL_Cat(segment, sizeof segment, " LIKE ");
                else S_SQL_Cat(segment, sizeof segment, curOp);
                if(g_S_SQL_TplError || !SQL_AppendValue(segment, sizeof segment, token, quoted))
                {
                    g_S_SQL_TplError = true;
                    return;
                }
            }
        }
        count++;
    }
    if(mode == 1 && opCount > 1 && opCount != count)
    {
        g_S_SQL_TplError = true;
        printf("[S_SQL_FormatQuery] Jumlah operator (%d) != jumlah kondisi (%d).", opCount, count);
        return;
    }
    while(vals[vpos] == ' ') vpos++;
    if(vals[vpos] != '\0')
    {
        g_S_SQL_TplError = true;
        return;
    }
    if(mode == 2)
    {
        S_SQL_TplAppendText(dest, size, len, "(");
        S_SQL_TplAppendText(dest, size, len, segment);
        S_SQL_TplAppendText(dest, size, len, ") VALUES (");
        S_SQL_TplAppendText(dest, size, len, valSeg);
        S_SQL_TplAppendText(dest, size, len, ")");
    }
    else S_SQL_TplAppendText(dest, size, len, segment);
}

stock bool:S_SQL_TplCheckCondition(const args[], bool:isInt)
{
    new bool:cond = true, any = false;
    new pos = 0;
    while(args[pos] != '\0')
    {
        new alias[S_SQL_FORMAT_NAME_SIZE];
        SQL_NextSimpleField(args, pos, alias, sizeof alias);
        any = true;
        if(isInt)
        {
            new v;
            if(!S_SQL_GetFormatInt(alias, v) || v == S_SQL_UNDEFINED_INT) cond = false;
        }
        else
        {
            new tmp[S_SQL_FORMAT_VALUE_SIZE];
            if(!S_SQL_GetFormatString(alias, tmp, sizeof tmp) || !tmp[0]) cond = false;
        }
    }
    return cond && any;
}

stock S_SQL_TplBuildColumnList(dest[], size, &len, const args[])
{
    new alias[S_SQL_FORMAT_NAME_SIZE], cols[S_SQL_FORMAT_VALUE_SIZE];
    S_SQL_FirstFormatAlias(args, alias, sizeof alias);
    if(g_S_SQL_TplError) return;
    if(!S_SQL_GetFormatString(alias, cols, sizeof cols) || !cols[0])
    {
        g_S_SQL_TplError = true;
        printf("[S_SQL_FormatQuery] Alias kolom tidak terdaftar / kosong: %s", alias);
        return;
    }
    new segment[SQL_LIST_SIZE] = "";
    new pos = 0, count = 0;
    while(cols[pos] != '\0')
    {
        new col[SQL_TOKEN_SIZE];
        SQL_NextSimpleField(cols, pos, col, sizeof col);
        if(g_S_SQL_TplError || (strcmp(col, "*") && !SQL_IsValidQualified(col)))
        {
            g_S_SQL_TplError = true;
            return;
        }
        if(count) S_SQL_Cat(segment, sizeof segment, ",");
        SQL_AppendQualified(segment, sizeof segment, col);
        if(g_S_SQL_TplError) return;
        count++;
    }
    if(!count)
    {
        g_S_SQL_TplError = true;
        return;
    }
    S_SQL_TplAppendText(dest, size, len, segment);
}

stock S_SQL_ProcessFormatRange(dest[], size, &len, const tpl[], start, end)
{
    new i = start;
    while(i < end)
    {
        if(g_S_SQL_TplError) return;
        if(tpl[i] != '[')
        {
            S_SQL_TplAppendChar(dest, size, len, tpl[i]); i++; continue;
        }
        new close = S_SQL_FindCharInRange(tpl, i + 1, end, ']');
        if(close == -1)
        {
            g_S_SQL_TplError = true;
            return;
        }
        new inside[160];
        S_SQL_ExtractRange(tpl, i + 1, close, inside, sizeof inside);
        new colon = strfind(inside, ":", false);
        if(colon == -1)
        {
            g_S_SQL_TplError = true;
            printf("[S_SQL_FormatQuery] Directive tanpa ':': [%s]", inside);
            return;
        }
        new dname[48], args[96];
        S_SQL_ExtractRange(inside, 0, colon, dname, sizeof dname);
        S_SQL_ExtractRange(inside, colon + 1, strlen(inside), args, sizeof args);
        S_SQL_StripAngleBrackets(args, sizeof args);

        if(!strcmp(dname, "IfStringHasValue", true) || !strcmp(dname, "IfIntHasValue", true))
        {
            new bool:cond = S_SQL_TplCheckCondition(args, !strcmp(dname, "IfIntHasValue", true));
            new j = close + 1;
            while(j < end && tpl[j] == ' ') j++;
            if(j < end && tpl[j] == '{')
            {
                new match = S_SQL_FindMatchingBrace(tpl, j, end);
                if(match == -1)
                {
                    g_S_SQL_TplError = true;
                    return;
                }
                if(cond) S_SQL_ProcessFormatRange(dest, size, len, tpl, j + 1, match);
                i = match + 1;
            }
            else i = close + 1;
            continue;
        }
        else if(!strcmp(dname, "Table", true))
        {
            new alias[S_SQL_FORMAT_NAME_SIZE], val[S_SQL_FORMAT_VALUE_SIZE];
            S_SQL_FirstFormatAlias(args, alias, sizeof alias);
            if(!S_SQL_GetFormatString(alias, val, sizeof val) || !SQL_IsValidQualified(val))
            {
                g_S_SQL_TplError = true;
                printf("[S_SQL_FormatQuery] Table tidak terdaftar / tidak valid: %s", alias);
            }
            else
            {
                new piece[SQL_TOKEN_SIZE + 8] = "";
                SQL_AppendQualified(piece, sizeof piece, val);
                S_SQL_TplAppendText(dest, size, len, piece);
            }
        }
        else if(!strcmp(dname, "EnterInt", true))
        {
            new alias[S_SQL_FORMAT_NAME_SIZE], v;
            S_SQL_FirstFormatAlias(args, alias, sizeof alias);
            if(!S_SQL_GetFormatInt(alias, v))
            {
                g_S_SQL_TplError = true; printf("[S_SQL_FormatQuery] Int tidak terdaftar: %s", alias);
            }
            else
            {
                new tmp[16]; format(tmp, sizeof tmp, "%d", v); S_SQL_TplAppendText(dest, size, len, tmp);
            }
        }
        else if(!strcmp(dname, "EnterString", true))
        {
            new alias[S_SQL_FORMAT_NAME_SIZE], val[S_SQL_FORMAT_VALUE_SIZE];
            S_SQL_FirstFormatAlias(args, alias, sizeof alias);
            if(!S_SQL_GetFormatString(alias, val, sizeof val))
            {
                g_S_SQL_TplError = true; printf("[S_SQL_FormatQuery] String tidak terdaftar: %s", alias);
            }
            else
            {
                new escapedValue[SQL_ESCAPED_SIZE + 4] = "";
                if(!SQL_AppendValue(escapedValue, sizeof escapedValue, val, 1))
                    g_S_SQL_TplError = true;
                else S_SQL_TplAppendText(dest, size, len, escapedValue);
            }
        }
        else if(!strcmp(dname, "EnterUnsigned", true))
        {
            new alias[S_SQL_FORMAT_NAME_SIZE], val[S_SQL_FORMAT_VALUE_SIZE], bool:valid = true;
            S_SQL_FirstFormatAlias(args, alias, sizeof alias);
            if(!S_SQL_GetFormatString(alias, val, sizeof val) || !val[0])
            {
                g_S_SQL_TplError = true;
            }
            else
            {
                for(new k = 0; val[k] != '\0'; k++)
                    if(val[k] < '0' || val[k] > '9') valid = false;
                if(!valid) g_S_SQL_TplError = true;
                else S_SQL_TplAppendText(dest, size, len, val);
            }
        }
        else if(!strcmp(dname, "DataUpdateFormat", true)) S_SQL_TplBuildPairs(dest, size, len, args, 0);
        else if(!strcmp(dname, "ConditionFormat", true)) S_SQL_TplBuildPairs(dest, size, len, args, 1);
        else if(!strcmp(dname, "ColumnListFormat", true)) S_SQL_TplBuildColumnList(dest, size, len, args);
        else if(!strcmp(dname, "InsertFormat", true)) S_SQL_TplBuildPairs(dest, size, len, args, 2);
        else
        {
            g_S_SQL_TplError = true; printf("[S_SQL_FormatQuery] Directive tidak dikenal: [%s]", inside);
        }
        i = close + 1;
    }
}

stock S_SQL_TplPrepareTable(const tpl[])
{
    g_S_SQL_TplHasTable = false;
    g_S_SQL_TplTable[0] = '\0';
    new idx = strfind(tpl, "[Table:", true);
    if(idx == -1) return;
    new start = idx + 7, end = start;
    while(tpl[end] != '\0' && tpl[end] != ']' && tpl[end] != ',') end++;
    new alias[S_SQL_FORMAT_NAME_SIZE], val[S_SQL_FORMAT_VALUE_SIZE];
    S_SQL_ExtractRange(tpl, start, end, alias, sizeof alias);
    S_SQL_StripAngleBrackets(alias, sizeof alias);
    if(S_SQL_GetFormatString(alias, val, sizeof val) && SQL_IsValidQualified(val))
    {
        S_SQL_CopyText(g_S_SQL_TplTable, sizeof g_S_SQL_TplTable, val);
        g_S_SQL_TplHasTable = true;
    }
}

stock bool:S_SQL_FormatQueryTo(dest[], size, const format[])
{
    if(size <= 0) return false;
    dest[0] = '\0';
    g_S_SQL_TplError = g_S_SQL_RegError;
    g_S_SQL_ParseError = false;
    if(!g_S_SQL_TplError)
    {
        S_SQL_TplPrepareTable(format);
        new len = 0;
        S_SQL_ProcessFormatRange(dest, size, len, format, 0, strlen(format));
        dest[len] = '\0';
    }
    new bool:ok = !g_S_SQL_TplError;
    if(!ok)
    {
        printf("[S_SQL_FormatQuery] Format tidak valid / data terlalu panjang, query dibatalkan: %s", format);
        dest[0] = '\0';
    }
    #if defined S_SQL_LOG_ACTIVE
        print(dest);
    #endif
    S_SQL_ClearRegisteredFormats();
    return ok;
}

forward [SQL_QUERY_SIZE] S_SQL_FormatQuery(const format[]);
stock S_SQL_FormatQuery(const format[])
{
    new result[SQL_QUERY_SIZE] = "";
    S_SQL_FormatQueryTo(result, sizeof result, format);
    return result;
}

stock bool:S_SQL_Run(const query[])
{
    if(!query[0])
    {
        printf("[S_SQL_Run] Query kosong / format tidak valid, tidak dijalankan.");
        return false;
    }
    if(SQL_CONNECTION == MYSQL_INVALID_HANDLE)
    {
        printf("[S_SQL_Run] Handle koneksi belum terhubung (dipanggil sebelum mysql_connect?). Query tidak dijalankan: %s", query);
        return false;
    }
    if(!task_get_yielded()) task_set_yielded(1);
    new ok = task_await(S_SQL_Query(SQL_CONNECTION, query));
    return ok != 0;
}

// ======================== [ Query Formatting System - Built-In Function ] ========================

stock bool:SQL_Update(const table[], const data_update[], const data_values[], const condition[] = "", const condition_value[] = "", E_SQL_CONDITION:condition_type = S_SQL_CONDITION_AND, limit = S_SQL_UNDEFINED_INT, const condition_operator[] = "=")
{
    if(!SQL_IsValidQualified(table))
    {
        printf("[SQL_Update] Nama tabel tidak valid: %s", table);
        return false;
    }
    if(!data_update[0] || !data_values[0])
    {
        printf("[SQL_Update] Daftar kolom dan values wajib diisi.");
        return false;
    }
    if((condition[0] && !condition_value[0]) || (!condition[0] && condition_value[0]))
    {
        printf("[SQL_Update] condition dan condition_value harus diisi berpasangan (mencegah UPDATE ke seluruh tabel tanpa sengaja).");
        return false;
    }
    if(condition_type != S_SQL_CONDITION_AND && condition_type != S_SQL_CONDITION_OR)
    {
        printf("[SQL_Update] Tipe kondisi tidak valid.");
        return false;
    }
    if(limit != S_SQL_UNDEFINED_INT && limit < 0)
    {
        printf("[SQL_Update] LIMIT negatif tidak valid.");
        return false;
    }
    S_SQL_RegisterFormatString(table, "table");
    S_SQL_RegisterFormatString(data_update, "data_update");
    S_SQL_RegisterFormatString(data_values, "data_values");
    S_SQL_RegisterFormatString(condition, "condition");
    S_SQL_RegisterFormatString(condition_value, "condition_value");
    S_SQL_RegisterFormatInt(_:condition_type, "condition_type");
    S_SQL_RegisterFormatInt(limit, "limit");
    S_SQL_RegisterFormatString(condition_operator, "condition_operator");
    new query[SQL_QUERY_SIZE];
    if(!S_SQL_FormatQueryTo(query, sizeof query, "UPDATE [Table:<table>] SET [DataUpdateFormat:<data_update,data_values>] [IfStringHasValue:<condition,condition_value>]{WHERE [ConditionFormat:<condition,condition_value,condition_type,condition_operator>]} [IfIntHasValue:<limit>]{LIMIT [EnterInt:<limit>]}")) return false;
    return S_SQL_Run(query);
}

stock bool:SQL_Insert(const table[], const datas[], const values[])
{
    if(!SQL_IsValidQualified(table))
    {
        printf("[SQL_Insert] Nama tabel tidak valid: %s", table);
        return false;
    }
    if(!datas[0] || !values[0])
    {
        printf("[SQL_Insert] Daftar kolom dan values wajib diisi.");
        return false;
    }
    S_SQL_RegisterFormatString(table, "table");
    S_SQL_RegisterFormatString(datas, "datas");
    S_SQL_RegisterFormatString(values, "values");
    new query[SQL_QUERY_SIZE];
    if(!S_SQL_FormatQueryTo(query, sizeof query, "INSERT INTO [Table:<table>] [InsertFormat:<datas,values>]")) return false;
    return S_SQL_Run(query);
}

stock bool:SQL_Select(const table[], const data[], const condition[] = "", const condition_value[] = "", E_SQL_CONDITION:condition_type = S_SQL_CONDITION_AND, limit = S_SQL_UNDEFINED_INT, offset = S_SQL_UNDEFINED_INT, const condition_operator[] = "=")
{
    if(!SQL_IsValidQualified(table))
    {
        printf("[SQL_Select] Nama tabel tidak valid: %s", table);
        return false;
    }
    if(!data[0])
    {
        printf("[SQL_Select] Daftar kolom kosong.");
        return false;
    }
    if((condition[0] && !condition_value[0]) || (!condition[0] && condition_value[0]))
    {
        printf("[SQL_Select] condition dan condition_value harus diisi berpasangan.");
        return false;
    }
    if(condition_type != S_SQL_CONDITION_AND && condition_type != S_SQL_CONDITION_OR)
    {
        printf("[SQL_Select] Tipe kondisi tidak valid.");
        return false;
    }
    if(limit != S_SQL_UNDEFINED_INT && limit < 0)
    {
        printf("[SQL_Select] LIMIT negatif tidak valid.");
        return false;
    }
    if(offset != S_SQL_UNDEFINED_INT && offset < 0)
    {
        printf("[SQL_Select] OFFSET negatif tidak valid.");
        return false;
    }
    S_SQL_RegisterFormatString(table, "table");
    S_SQL_RegisterFormatString(data, "data");
    S_SQL_RegisterFormatString(condition, "condition");
    S_SQL_RegisterFormatString(condition_value, "condition_value");
    S_SQL_RegisterFormatInt(_:condition_type, "condition_type");
    S_SQL_RegisterFormatInt(limit, "limit");
    S_SQL_RegisterFormatInt(offset, "offset");
    S_SQL_RegisterFormatString(condition_operator, "condition_operator");
    new offsetLimit[32] = "";
    if(limit == S_SQL_UNDEFINED_INT && offset != S_SQL_UNDEFINED_INT) S_SQL_CopyText(offsetLimit, sizeof offsetLimit, "18446744073709551615");
    S_SQL_RegisterFormatString(offsetLimit, "offset_limit");
    new query[SQL_QUERY_SIZE];
    if(!S_SQL_FormatQueryTo(query, sizeof query, "SELECT [ColumnListFormat:<data>] FROM [Table:<table>] [IfStringHasValue:<condition,condition_value>]{WHERE [ConditionFormat:<condition,condition_value,condition_type,condition_operator>]} [IfIntHasValue:<limit>]{LIMIT [EnterInt:<limit>]}[IfStringHasValue:<offset_limit>]{ LIMIT [EnterUnsigned:<offset_limit>]} [IfIntHasValue:<offset>]{OFFSET [EnterInt:<offset>]}")) return false;
    return S_SQL_Run(query);
}

stock SQL_Delete(const table[],const condition[]="",const condition_value[]="",E_SQL_CONDITION:condition_type=S_SQL_CONDITION_AND,const condition_operator[]="=",limit=S_SQL_UNDEFINED_INT)
{
    if(!SQL_IsValidQualified(table))
    {
        printf("[SQL_Delete] Nama tabel tidak valid: %s", table);
        return false;
    }
    if((condition[0] && !condition_value[0]) || (!condition[0] && condition_value[0]))
    {
        printf("[SQL_Delete] condition dan condition_value harus diisi berpasangan.");
        return false;
    }
    if(condition_type != S_SQL_CONDITION_AND && condition_type != S_SQL_CONDITION_OR)
    {
        printf("[SQL_Delete] Tipe kondisi tidak valid.");
        return false;
    }
    if(limit != S_SQL_UNDEFINED_INT && limit < 0)
    {
        printf("[SQL_Delete] LIMIT negatif tidak valid.");
        return false;
    }
    S_SQL_RegisterFormatString(table,"table");
    S_SQL_RegisterFormatString(condition,"condition");
    S_SQL_RegisterFormatString(condition_value,"condition_value");
    S_SQL_RegisterFormatInt(_:condition_type,"condition_type");
    S_SQL_RegisterFormatString(condition_operator,"condition_operator");
    S_SQL_RegisterFormatInt(limit,"limit");
    new query[SQL_QUERY_SIZE];
    if(!S_SQL_FormatQueryTo(query,sizeof query,"DELETE FROM [Table:<table>] [IfStringHasValue:<condition,condition_value,condition_operator>]{[IfIntHasValue:<condition_type>]{WHERE [ConditionFormat:<condition,condition_value,condition_type,condition_operator>]}} [IfIntHasValue:<limit>]{LIMIT [EnterInt:<limit>]}")) return false;
    return S_SQL_Run(query);
}

// ======================== [ Query Chain Format ] ========================

enum E_SQL_OPERATOR {
    SQL_EQUAL,
    SQL_NOT_EQUAL,
    SQL_GREATER,
    SQL_GREATER_EQUAL,
    SQL_LESS,
    SQL_LESS_EQUAL,
    SQL_LIKE
}

enum E_SQL_ORDER {
    SQL_ASC,
    SQL_DESC
}

enum E_SQLB_MODE {
    SQLB_MODE_NONE,
    SQLB_MODE_SELECT,
    SQLB_MODE_UPDATE,
    SQLB_MODE_INSERT,
    SQLB_MODE_DELETE
}

#define S_SQL.%0; S_SQL_Exec((S_SQLInt_Begin(),_SQLC:%0.SQLZ@));
#define _SQLC:%0(%1).%2@ SQLB_%0(%1),_SQLC:%2@
#define SQLZ@ S_SQLInt_End()

new E_SQLB_MODE:g_SQLB_Mode;
new g_SQLB_Table[SQL_TOKEN_SIZE];
new g_SQLB_Columns[SQL_LIST_SIZE];
new g_SQLB_Values[SQL_LIST_SIZE];
new g_SQLB_Where[SQL_LIST_SIZE];
new g_SQLB_Order[SQL_TOKEN_SIZE * 2];
new g_SQLB_Limit;
new g_SQLB_Offset;

static stock S_SQLInt_Fail(const reason[], const detail[] = "")
{
    g_S_SQL_TplError = true;
    printf("[S_SQL] %s %s", reason, detail);
}

static stock bool:S_SQLInt_SetMode(E_SQLB_MODE:mode)
{
    if(g_SQLB_Mode != SQLB_MODE_NONE && g_SQLB_Mode != mode)
    {
        S_SQLInt_Fail("Select/Update/Insert/Delete tidak boleh dicampur dalam satu rantai.");
        return false;
    }
    g_SQLB_Mode = mode;
    return true;
}

static stock bool:S_SQLInt_Column(dest[], size, const column[])
{
    if(!SQL_IsValidQualified(column))
    {
        S_SQLInt_Fail("Nama kolom tidak valid:", column);
        return false;
    }
    SQL_AppendQualified(dest, size, column);
    return !g_S_SQL_TplError;
}

static stock S_SQLInt_AppendString(dest[], size, const value[])
{
    if(!SQL_AppendValue(dest, size, value, 1)) S_SQLInt_Fail("Value string gagal di-escape / terlalu panjang.");
}

stock S_SQLInt_Begin()
{
    g_S_SQL_TplError = false;
    g_SQLB_Mode = SQLB_MODE_NONE;
    g_SQLB_Table[0] = '\0';
    g_SQLB_Columns[0] = '\0';
    g_SQLB_Values[0] = '\0';
    g_SQLB_Where[0] = '\0';
    g_SQLB_Order[0] = '\0';
    g_SQLB_Limit = S_SQL_UNDEFINED_INT;
    g_SQLB_Offset = S_SQL_UNDEFINED_INT;
    return 1;
}

stock SQLB_Table(const table[])
{
    if(g_SQLB_Table[0]) S_SQLInt_Fail("Table ditulis dua kali:", table);
    else if(!SQL_IsValidQualified(table) || strlen(table) >= sizeof g_SQLB_Table) S_SQLInt_Fail("Nama tabel tidak valid:", table);
    else S_SQL_CopyText(g_SQLB_Table, sizeof g_SQLB_Table, table);
    return 1;
}

stock SQLB_Select(const columns[])
{
    if(!S_SQLInt_SetMode(SQLB_MODE_SELECT)) return 0;
    new pos = 0, column[SQL_TOKEN_SIZE];
    while(columns[pos] != '\0')
    {
        SQL_NextSimpleField(columns, pos, column, sizeof column);
        if(g_SQLB_Columns[0]) S_SQL_Cat(g_SQLB_Columns, sizeof g_SQLB_Columns, ",");
        if(!strcmp(column, "*") && column[0]) S_SQL_Cat(g_SQLB_Columns, sizeof g_SQLB_Columns, "*");
        else if(!S_SQLInt_Column(g_SQLB_Columns, sizeof g_SQLB_Columns, column)) return 0;
    }
    return 1;
}

static stock bool:S_SQLInt_BeginSet(const column[])
{
    if(!S_SQLInt_SetMode(SQLB_MODE_UPDATE)) return false;
    if(g_SQLB_Columns[0]) S_SQL_Cat(g_SQLB_Columns, sizeof g_SQLB_Columns, ",");
    if(!S_SQLInt_Column(g_SQLB_Columns, sizeof g_SQLB_Columns, column)) return false;
    return S_SQL_Cat(g_SQLB_Columns, sizeof g_SQLB_Columns, "=");
}

stock SQLB_Update(const column[], const value[])
{
    if(S_SQLInt_BeginSet(column)) S_SQLInt_AppendString(g_SQLB_Columns, sizeof g_SQLB_Columns, value);
    return 1;
}

static stock bool:S_SQLInt_BeginInsert(const column[])
{
    if(!S_SQLInt_SetMode(SQLB_MODE_INSERT)) return false;
    if(g_SQLB_Columns[0])
    {
        S_SQL_Cat(g_SQLB_Columns, sizeof g_SQLB_Columns, ",");
        S_SQL_Cat(g_SQLB_Values, sizeof g_SQLB_Values, ",");
    }
    return S_SQLInt_Column(g_SQLB_Columns, sizeof g_SQLB_Columns, column);
}

stock SQLB_Insert(const column[], const value[])
{
    if(S_SQLInt_BeginInsert(column)) S_SQLInt_AppendString(g_SQLB_Values, sizeof g_SQLB_Values, value);
    return 1;
}

stock SQLB_Delete()
{
    S_SQLInt_SetMode(SQLB_MODE_DELETE);
    return 1;
}

static stock bool:S_SQLInt_BeginWhere(const column[], E_SQL_OPERATOR:op, const glue[])
{
    static const operators[E_SQL_OPERATOR][] = {"=", "!=", ">", ">=", "<", "<=", " LIKE "};
    if(_:op < 0 || _:op >= sizeof operators)
    {
        S_SQLInt_Fail("Operator kondisi tidak valid.");
        return false;
    }
    if(g_SQLB_Where[0]) S_SQL_Cat(g_SQLB_Where, sizeof g_SQLB_Where, glue);
    if(!S_SQLInt_Column(g_SQLB_Where, sizeof g_SQLB_Where, column)) return false;
    return S_SQL_Cat(g_SQLB_Where, sizeof g_SQLB_Where, operators[op]);
}

stock SQLB_AndWhere(const column[], E_SQL_OPERATOR:op, const value[])
{
    if(S_SQLInt_BeginWhere(column, op, " AND ")) S_SQLInt_AppendString(g_SQLB_Where, sizeof g_SQLB_Where, value);
    return 1;
}

stock SQLB_OrWhere(const column[], E_SQL_OPERATOR:op, const value[])
{
    if(S_SQLInt_BeginWhere(column, op, " OR ")) S_SQLInt_AppendString(g_SQLB_Where, sizeof g_SQLB_Where, value);
    return 1;
}

stock SQLB_Where(const column[], E_SQL_OPERATOR:op, const value[])
{
    if(S_SQLInt_BeginWhere(column, op, " AND ")) S_SQLInt_AppendString(g_SQLB_Where, sizeof g_SQLB_Where, value);
    return 1;
}

stock SQLB_OrderBy(const column[], E_SQL_ORDER:direction = SQL_ASC)
{
    if(g_SQLB_Order[0]) S_SQL_Cat(g_SQLB_Order, sizeof g_SQLB_Order, ",");
    if(S_SQLInt_Column(g_SQLB_Order, sizeof g_SQLB_Order, column)) S_SQL_Cat(g_SQLB_Order, sizeof g_SQLB_Order, direction == SQL_DESC ? (" DESC") : (" ASC"));
    return 1;
}

stock SQLB_Limit(limit)
{
    if(limit < 0) S_SQLInt_Fail("LIMIT negatif tidak valid.");
    else g_SQLB_Limit = limit;
    return 1;
}

stock SQLB_Offset(offset)
{
    if(offset < 0) S_SQLInt_Fail("OFFSET negatif tidak valid.");
    else g_SQLB_Offset = offset;
    return 1;
}

static stock S_SQLInt_AppendTail(query[], size, const keyword[], const text[])
{
    if(!text[0]) return;
    S_SQL_Cat(query, size, keyword);
    S_SQL_Cat(query, size, text);
}

static stock bool:S_SQLInt_Build(query[], size)
{
    query[0] = '\0';
    if(g_S_SQL_TplError) return false;
    if(!g_SQLB_Table[0])
    {
        S_SQLInt_Fail("Rantai belum punya .Table().");
        return false;
    }
    new table[SQL_TOKEN_SIZE + 8];
    SQL_AppendQualified(table, sizeof table, g_SQLB_Table);
    switch(g_SQLB_Mode)
    {
        case SQLB_MODE_SELECT:
        {
            S_SQLInt_AppendTail(query, size, "SELECT ", g_SQLB_Columns);
            S_SQLInt_AppendTail(query, size, " FROM ", table);
        }
        case SQLB_MODE_UPDATE:
        {
            S_SQLInt_AppendTail(query, size, "UPDATE ", table);
            S_SQLInt_AppendTail(query, size, " SET ", g_SQLB_Columns);
        }
        case SQLB_MODE_INSERT:
        {
            if(g_SQLB_Where[0] || g_SQLB_Order[0] || g_SQLB_Limit != S_SQL_UNDEFINED_INT)
                S_SQLInt_Fail("Insert tidak bisa memakai Where/OrderBy/Limit.");
            S_SQLInt_AppendTail(query, size, "INSERT INTO ", table);
            S_SQLInt_AppendTail(query, size, " (", g_SQLB_Columns);
            S_SQLInt_AppendTail(query, size, ") VALUES (", g_SQLB_Values);
            S_SQL_Cat(query, size, ")");
        }
        case SQLB_MODE_DELETE:
        {
            S_SQLInt_AppendTail(query, size, "DELETE FROM ", table);
        }
        default: S_SQLInt_Fail("Rantai belum punya Select/Update/Insert/Delete.");
    }
    S_SQLInt_AppendTail(query, size, " WHERE ", g_SQLB_Where);
    S_SQLInt_AppendTail(query, size, " ORDER BY ", g_SQLB_Order);
    new number[48];
    if(g_SQLB_Offset != S_SQL_UNDEFINED_INT && g_SQLB_Mode != SQLB_MODE_SELECT) S_SQLInt_Fail("Offset hanya untuk Select.");
    if(g_SQLB_Limit != S_SQL_UNDEFINED_INT)
    {
        format(number, sizeof number, " LIMIT %d", g_SQLB_Limit);
        S_SQL_Cat(query, size, number);
    }
    else if(g_SQLB_Offset != S_SQL_UNDEFINED_INT) S_SQL_Cat(query, size, " LIMIT 18446744073709551615");
    if(g_SQLB_Offset != S_SQL_UNDEFINED_INT)
    {
        format(number, sizeof number, " OFFSET %d", g_SQLB_Offset);
        S_SQL_Cat(query, size, number);
    }
    if(g_S_SQL_TplError) query[0] = '\0';
    return !g_S_SQL_TplError;
}

stock S_SQLInt_End() return 0;

stock bool:S_SQL_Exec(unused)
{
    #pragma unused unused
    new query[SQL_QUERY_SIZE];
    if(!S_SQLInt_Build(query, sizeof query))
    {
        printf("[S_SQL] Query builder dibatalkan.");
        return false;
    }
    #if defined S_SQL_LOG_ACTIVE
        print(query);
    #endif
    return S_SQL_Run(query);
}
#endif