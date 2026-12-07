#ifndef CMDOS_CHKDSK_REU_H
#define CMDOS_CHKDSK_REU_H

struct chkdsk_report {
    unsigned int files, repaired, shortened, reclaimed;
};

unsigned char chkdsk_reu(unsigned char banks, unsigned char slots,
                         struct chkdsk_report* report);

#endif
