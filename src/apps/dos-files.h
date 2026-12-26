/* Resident file operations. Only the matching names cross the MMU gate. */
enum { FILE_DELETE, FILE_RENAME, FILE_COPY };

static unsigned char confirm_delete(void)
{
    unsigned char key;
    cputs(TXT_CONFIRM_PROMPT);
    call(KRNL_KEY_READ);
    key = KRNL_REQUEST.result;
    cputs("\r\n");
    return key == CMDOS_YES_LOWER || key == CMDOS_YES_UPPER;
}

static void file_command(char* args, unsigned char action)
{
    Path src, dst;
    static const char* const messages[] = {
        TXT_COPY_DONE, TXT_COPY_BAD_PATH, TXT_COPY_UNMOUNTED, TXT_COPY_MISSING,
        TXT_COPY_TYPE, TXT_COPY_DEST, TXT_COPY_ERROR, TXT_COPY_PARTIAL
    };
    char name[17], matched[17];
    unsigned char failed = 1;
    char* source = 0;
    char* target = 0;
    char* word;
    unsigned char i, result, ask = 0;
    char* request = (char*)KRNL_REQUEST.data;

    while (*(word = next_word(&args))) {
        if (!action && (!strcmp(word, "/p") || !strcmp(word, "/P"))) ask = 1;
        else if (!source) source = word;
        else if (action && !target) target = word;
        else goto usage;
    }
    if (!source || !dos_path(source, current_drive, 0, &src)) goto usage;
    if (action == FILE_COPY) {
        if (!target) target = "";
        /* A destination CD cannot move the source directory. */
        if (strchr(target,'/')) {
            char prefix[3]="";
            if (target[1]==':') memcpy(prefix,target,2);
            if (!dos_path(prefix,current_drive,1,&dst) || dst.device==src.device) goto usage;
        }
        if (!dos_path(target,current_drive,1,&dst)) goto usage;
    } else if (action && (!target || !dos_path(target, *target == '.' ? current_drive : src.device, KRNL_PATH_LEAF_ONLY, &dst) ||
                    src.device != dst.device)) goto usage;
    if (!collect_matches(&src) || !match_count) {
        cputs(TXT_FILE_NOT_FOUND);
        goto done;
    }
    if (action && match_count > 1 && *dst.name && !dos_wild(dst.name)) {
        cputs(action == FILE_COPY ? TXT_COPY_USAGE : TXT_RENAME_PATTERN);
        goto done;
    }
    if (!action && !ask && (!strcmp(src.name, "*") || !strcmp(src.name, "*.*"))) {
        cputs(TXT_DELETE_ALL);
        if (!confirm_delete()) goto done;
    }
    failed = 0;
    for (i = 0; i < match_count; ++i) {
        KRNL_REQUEST.x = i;
        KRNL_REQUEST.style = 0;
        call(KRNL_SHELL_MATCH);
        strcpy(matched, request);
        if (!krnl_valid_filename(matched)) {
            failed = 1;
            cputs(TXT_BAD_FILENAME);
            continue;
        }
        if (action) {
            if (!dos_destination(dst.name, matched, name)) {
                failed = 1;
                cputs(TXT_BAD_FILENAME);
                continue;
            }
            if (action == FILE_COPY) {
                KRNL_REQUEST.x = src.device;
                KRNL_REQUEST.y = dst.device;
                strcpy(request + KRNL_COPY_DESTINATION, name);
                call(KRNL_COPY);
                result = KRNL_REQUEST.result;
                if (result != KRNL_COPY_OK) failed = 1;
                if (match_count > 1) {
                    write_text(matched, 1);
                    cputs("  ");
                }
                cputs(messages[result - KRNL_COPY_OK]);
                cputs("\r\n");
                continue;
            }
            strcpy(request, "r0:");
            strcat(request, name);
            strcat(request, src.device ? "=" : "=0:");
        } else {
            if (ask) {
                cputs(TXT_DELETE_FILE);
                write_text(matched, 1);
                cputs("?");
                if (!confirm_delete()) continue;
            }
            strcpy(request, "s0:");
        }
        strcat(request, matched);
        KRNL_REQUEST.device = src.device;
        call(KRNL_DISK_COMMAND);
        result = KRNL_REQUEST.result;
        if (!action) {
            write_text(matched, 1);
            cputs(": ");
        }
        cputs(result == (action ? 0 : 1) ? (action ? TXT_RENAMED : TXT_DELETED)
                                         : TXT_DISK_ERROR);
    }
    goto done;

usage:
    cputs(action == FILE_COPY ? TXT_COPY_USAGE : action ? TXT_RENAME_USAGE : TXT_DELETE_USAGE);
done:
    if (action == FILE_COPY) {
        KRNL_REQUEST.y = failed;
        call(KRNL_SHELL_RESULT);
    }
}
