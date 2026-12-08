#include "Texttd.h"

static VMWSTR sms_data = NULL;
VMBOOL selector_started = VM_FALSE;
VMINT exit_timer_id = -1;
VMINT trigeris = 0;
VMINT trigeris1 = 0;
VMINT trigeris2 = 0;
VMINT response = 1;

void vm_main(void)
{
    vm_reg_sysevt_callback(handle_sysevt);
    response = vm_selector_run(0, 0, file);
}

void handle_sysevt(VMINT message, VMINT param)
{
    switch (message) {
        case VM_MSG_CREATE:
        case VM_MSG_ACTIVE:

            break;

        case VM_MSG_PAINT:

            if (trigeris != 0) {
                vm_exit_app();
            }
            if (trigeris1 == 1) {
                trigeris2 = 1;
            }
            if (response == 0) {
                trigeris1 = 1;
            }
            if (trigeris2 == 1) {
                vm_exit_app();
            }
            break;

        case VM_MSG_INACTIVE:

            break;

        case VM_MSG_QUIT:

            break;
    }
}

VMINT file(VMWCHAR* file_path, VMINT wlen)
{
    trigeris1 = 0;
    trigeris2 = 0;
    read_file_data(file_path);
    return 0;
}

VMINT read_file_data(VMWSTR path)
{
    VMFILE file;
    VMUINT nread;

    VMCHAR ascii_data[501];
    VMWCHAR ucs2_data[2000];

    file = vm_file_open(path, MODE_READ, FALSE);

    if (file < 0) {
        if (exit_timer_id < 0) {
            exit_timer_id = vm_create_timer(100, exit_timer_callback);
        }

        return -1;
    }

    vm_file_read(file, ascii_data, 500, &nread);
    vm_file_close(file);

    if (nread > 500) nread = 500;

    ascii_data[nread] = '\0';

    vm_ascii_to_ucs2(ucs2_data, sizeof(ucs2_data), ascii_data);

    VMINT len = vm_wstrlen(ucs2_data);

    if (sms_data) {
        vm_free(sms_data);
        sms_data = NULL;
    }

    sms_data = vm_malloc((len + 1) * sizeof(VMWCHAR));

    if (!sms_data) {
        if (exit_timer_id < 0) {
            exit_timer_id = vm_create_timer(100, exit_timer_callback);
        }

        return -1;
    }

    vm_wstrcpy(sms_data, ucs2_data);

    vm_sms_add_msg_data_t msg_data;
    memset(&msg_data, 0, sizeof(msg_data));

    msg_data.status = VM_SMS_STATUS_DRAFT;
    msg_data.storage_type = VM_SMS_STORAGE_ME;
    msg_data.sim_id = VM_SMS_SIM_1;
    msg_data.content = (VMSTR)sms_data;
    msg_data.content_size = len + 1;

    VMINT ret;

    ret = vm_sms_add_msg(&msg_data, mre_msg_callback, NULL);

    if (ret < 0) {
        vm_free(sms_data);
        sms_data = NULL;

        if (exit_timer_id < 0) {
            exit_timer_id = vm_create_timer(100, exit_timer_callback);
        }

        return ret;
    }

    return 0;
}

static void mre_msg_callback(vm_sms_callback_t* callback_data)
{
    if (callback_data->result != 1) {
        if (sms_data) {
            vm_free(sms_data);
            sms_data = NULL;
        }

        if (exit_timer_id < 0) {
            exit_timer_id = vm_create_timer(100, exit_timer_callback);
        }

        return;
    }

    if (callback_data->cause != VM_SMS_CAUSE_NO_ERROR) {
        if (sms_data) {
            vm_free(sms_data);
            sms_data = NULL;
        }

        if (exit_timer_id < 0) {
            exit_timer_id = vm_create_timer(100, exit_timer_callback);
        }

        return;
    }

    switch (callback_data->action) {
        case VM_SMS_ACTION_SAVE:

            if (sms_data) {
                vm_free(sms_data);
                sms_data = NULL;
            }

            if (exit_timer_id < 0) {
                exit_timer_id = vm_create_timer(100, exit_timer_callback);
            }

            break;
    }
}

void exit_timer_callback(VMINT tid)
{
    vm_delete_timer(tid);
    exit_timer_id = -1;
    vm_exit_app();
}

