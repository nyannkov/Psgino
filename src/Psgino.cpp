/*
 * MIT License, see the LICENSE file for details.
 *
 * Copyright (c) 2023 nyannkov
 */
#include "Psgino.h"

namespace {

void LegacyWriteCallbackAdapter(
    uint8_t addr,
    uint8_t data,
    void *user_data
) {
    auto legacy_cb = reinterpret_cast<Psgino::LegacyWriteCallback>(user_data);
    if ( legacy_cb != nullptr ) {
        legacy_cb(addr, data);
    }
}

void LegacyResetCallbackAdapter(void *user_data) {
    auto legacy_cb = reinterpret_cast<Psgino::LegacyResetCallback>(user_data);
    if ( legacy_cb != nullptr ) {
        legacy_cb();
    }
}

void LegacyUserCallbackAdapter(uint8_t ch, int32_t params, void *user_data) {
    auto legacy_cb = reinterpret_cast<Psgino::LegacyUserCallback>(user_data);
    if ( legacy_cb != nullptr ) {
        legacy_cb(ch, params);
    }
}

}

Psgino::Psgino() {

    this->slot0 = PsgCtrl::SLOT{};
    this->p_write = nullptr;
    this->p_write_context = nullptr;
    this->p_reset = nullptr;
    this->p_reset_context = nullptr;
    this->ch0 = PsgCtrl::CHANNEL_INFO{};
    this->ch1 = PsgCtrl::CHANNEL_INFO{};
    this->ch2 = PsgCtrl::CHANNEL_INFO{};
}

Psgino::Psgino(
        WriteCallback write,
        ResetCallback reset,
        void *user_data,
        float fs_clock,
        uint16_t proc_freq
) {
    Psgino::Initialize(write, reset, user_data, fs_clock, proc_freq);
}

Psgino::Psgino(
        LegacyWriteCallback write,
        float fs_clock,
        uint16_t proc_freq,
        LegacyResetCallback reset
) {

    Psgino::Initialize(write, fs_clock, proc_freq, reset);
}

void Psgino::SetMML(const char *mml, uint16_t mode) {

    PsgCtrl::set_mml(this->slot0, mml, mode);
}

void Psgino::Play() {

    this->slot0.gl_info.sys_request.CTRL_REQ = PsgCtrl::CTRL_REQ_PLAY;
    this->slot0.gl_info.sys_request.CTRL_REQ_FLAG = 1;
}

void Psgino::Stop() {

    this->slot0.gl_info.sys_request.CTRL_REQ = PsgCtrl::CTRL_REQ_STOP;
    this->slot0.gl_info.sys_request.CTRL_REQ_FLAG = 1;
}

Psgino::PlayStatus Psgino::GetStatus() const {

    switch ( this->slot0.gl_info.sys_status.CTRL_STAT ) {

    case PsgCtrl::CTRL_STAT_STOP:
        return Psgino::PlayStop;

    case PsgCtrl::CTRL_STAT_PLAY:
        return Psgino::Playing;

    case PsgCtrl::CTRL_STAT_END:
        return Psgino::PlayEnd;

    default:
        return Psgino::PlayStop;
    }
}

void Psgino::SetUserCallback(UserCallback cb, void *user_data) {

    PsgCtrl::set_user_callback(this->slot0, cb, user_data);
}

void Psgino::SetUserCallback(LegacyUserCallback cb) {

    PsgCtrl::set_user_callback(
        this->slot0,
        LegacyUserCallbackAdapter,
        reinterpret_cast<void*>(cb)
    );
}

void Psgino::SetSpeedFactor(uint16_t speed_factor) {

    PsgCtrl::set_speed_factor(this->slot0, speed_factor);
}

uint16_t Psgino::GetSpeedFactor() const {

    return this->slot0.gl_info.speed_factor;
}

void Psgino::ShiftFrequency(int16_t shift_degrees) {

    PsgCtrl::shift_frequency(this->slot0, shift_degrees);
}

int16_t Psgino::GetFrequencyShiftDegrees() const {

    return this->slot0.gl_info.shift_degrees;
}

void Psgino::Initialize(
        WriteCallback write,
        ResetCallback reset,
        void *user_data,
        float fs_clock,
        uint16_t proc_freq
) {

    this->p_write = write;
    this->p_write_context = user_data;

    this->p_reset = reset;
    this->p_reset_context = user_data;

    PsgCtrl::init_slot(
            this->slot0,
            (uint32_t)(fs_clock*100+0.5F),
            proc_freq,
            false,
            &this->ch0,
            &this->ch1,
            &this->ch2
    );
}

void Psgino::Initialize(
        LegacyWriteCallback write,
        float fs_clock,
        uint16_t proc_freq,
        LegacyResetCallback reset
) {
    this->p_write = LegacyWriteCallbackAdapter;
    this->p_write_context = reinterpret_cast<void*>(write);

    this->p_reset = LegacyResetCallbackAdapter;
    this->p_reset_context = reinterpret_cast<void*>(reset);

    PsgCtrl::init_slot(
            this->slot0,
            (uint32_t)(fs_clock*100+0.5F),
            proc_freq,
            false,
            &this->ch0,
            &this->ch1,
            &this->ch2
    );
}

void Psgino::Proc() {

    PsgCtrl::control_psg(this->slot0);

    if ( this->p_write != nullptr ) {
        for ( uint8_t addr = 0; addr <= 0xF; addr++ ) {

            if ( ( (this->slot0.psg_reg.flags_addr >> addr) & 0x1 ) != 0 ) {

                this->p_write(addr, this->slot0.psg_reg.data[addr], this->p_write_context);
            }
        }
    }

    this->slot0.psg_reg.flags_addr = 0;
    this->slot0.psg_reg.flags_mixer = 0;
}

void Psgino::Reset() {

    PsgCtrl::reset(this->slot0);

    if ( this->p_reset != nullptr ) {

        this->p_reset(this->p_reset_context);
    }

    if ( this->p_write != nullptr ) {

        for ( uint8_t addr = 0; addr <= 0xF; addr++ ) {

            this->p_write(addr, (addr == 0x7) ? 0x3F : 0x00, this->p_write_context);
        }
    }
}

void Psgino::FinishPrimaryLoop(bool force) {

    this->slot0.gl_info.sys_request.FIN_PRI_LOOP_REQ_FLAG = 1;
    if ( force ) {
        this->slot0.gl_info.sys_request.FIN_PRI_LOOP_REQ = PsgCtrl::FIN_PRI_LOOP_REQ_FORCE;
    } else {
        this->slot0.gl_info.sys_request.FIN_PRI_LOOP_REQ = PsgCtrl::FIN_PRI_LOOP_REQ_NORMAL;
    }
}

PsginoZ::PsginoZ() : Psgino() {

    this->slot1 = PsgCtrl::SLOT{};
    this->ch0_se = PsgCtrl::CHANNEL_INFO{};
    this->reg_mask = 0;
    this->mixer_mask = 0;
}

PsginoZ::PsginoZ(
        WriteCallback write,
        ResetCallback reset,
        void *user_data,
        float fs_clock,
        uint16_t proc_freq
) {
    PsginoZ::Initialize(write, reset, user_data, fs_clock, proc_freq);
}

PsginoZ::PsginoZ(
        LegacyWriteCallback write,
        float fs_clock,
        uint16_t proc_freq,
        LegacyResetCallback reset
) {
    PsginoZ::Initialize(write, fs_clock, proc_freq, reset);
}

void PsginoZ::SetSeMML(const char *mml, uint16_t mode) {

    PsgCtrl::set_mml(this->slot1, mml, mode);
}

PsginoZ::PlayStatus PsginoZ::GetSeStatus() const {

    switch ( this->slot1.gl_info.sys_status.CTRL_STAT ) {

    case PsgCtrl::CTRL_STAT_STOP:
        return Psgino::PlayStop;

    case PsgCtrl::CTRL_STAT_PLAY:
        return Psgino::Playing;

    case PsgCtrl::CTRL_STAT_END:
        return Psgino::PlayEnd;

    default:
        return Psgino::PlayStop;
    }
}

void PsginoZ::PlaySe() {

    this->slot1.gl_info.sys_request.CTRL_REQ = PsgCtrl::CTRL_REQ_PLAY;
    this->slot1.gl_info.sys_request.CTRL_REQ_FLAG = 1;
}

void PsginoZ::StopSe() {

    this->slot1.gl_info.sys_request.CTRL_REQ = PsgCtrl::CTRL_REQ_STOP;
    this->slot1.gl_info.sys_request.CTRL_REQ_FLAG = 1;
}

void PsginoZ::SetSeUserCallback(UserCallback cb, void *user_data) {

    PsgCtrl::set_user_callback(this->slot1, cb, user_data);
}

void PsginoZ::SetSeUserCallback(LegacyUserCallback cb) {

    PsgCtrl::set_user_callback(
        this->slot1,
        LegacyUserCallbackAdapter,
        reinterpret_cast<void*>(cb)
    );
}

void PsginoZ::SetSeSpeedFactor(uint16_t speed_factor) {

    PsgCtrl::set_speed_factor(this->slot1, speed_factor);
}

uint16_t PsginoZ::GetSeSpeedFactor() const {

    return this->slot1.gl_info.speed_factor;
}

void PsginoZ::ShiftSeFrequency(int16_t shift_degrees) {

    PsgCtrl::shift_frequency(this->slot1, shift_degrees);
}

int16_t PsginoZ::GetSeFrequencyShiftDegrees() const {

    return this->slot1.gl_info.shift_degrees;
}

void PsginoZ::Initialize(
        WriteCallback write,
        ResetCallback reset,
        void *user_data,
        float fs_clock,
        uint16_t proc_freq
) {

    Psgino::Initialize(write, reset, user_data, fs_clock, proc_freq);

    PsgCtrl::init_slot(
            this->slot1,
            (uint32_t)(fs_clock*100+0.5F),
            proc_freq,
            true,
            &this->ch0_se
    );

    this->reg_mask = 0;
    this->mixer_mask = 0;
}

void PsginoZ::Initialize(
        LegacyWriteCallback write,
        float fs_clock,
        uint16_t proc_freq,
        LegacyResetCallback reset
) {

    Psgino::Initialize(write, fs_clock, proc_freq, reset);

    PsgCtrl::init_slot(
            this->slot1,
            (uint32_t)(fs_clock*100+0.5F),
            proc_freq,
            true,
            &this->ch0_se
    );

    this->reg_mask = 0;
    this->mixer_mask = 0;
}

void PsginoZ::Proc() {

    uint16_t masked_flags_addr;
    uint16_t mixer;

    PsgCtrl::control_psg(this->slot0);
    PsgCtrl::control_psg(this->slot1);

    for ( uint8_t i = 0; i < PsgCtrl::NUM_CHANNEL; i++ ) {

        /* MASK TP AND VOLUME CONTROL */
        if ( ( this->slot1.psg_reg.flags_mixer & (1 << i) ) != 0 ) {

            if ( ( this->slot1.psg_reg.data[0x7] & (1 << i) ) == 0 ) {

                this->mixer_mask |= (0x1 << i);
                this->reg_mask   |= (0x3 << (0x2*i));
                this->reg_mask   |= (0x1 << (0x8+i));
            }

            /* MASK NOISE SETTINGS */
            if ( ( this->slot1.psg_reg.data[0x7] & (1 << (0x3+i)) ) == 0 ) {

                this->mixer_mask |= (0x1 << i);
                this->mixer_mask |= (0x7 << 0x3);
                this->reg_mask   |= (0x1 << 0x6);
                this->reg_mask   |= (0x1 << (0x8+i));
            }

            /* MASK HW ENV SETTINGS */
            if ( ( this->slot1.psg_reg.data[0x8+i] & 0x10 ) != 0 ) {

                this->reg_mask   |= (0x7 << 0xB);
            }
        }
    }

    masked_flags_addr = this->slot0.psg_reg.flags_addr & ~this->reg_mask;

    mixer  = this->slot0.psg_reg.data[0x7] & ~this->mixer_mask;
    mixer |= this->slot1.psg_reg.data[0x7] & this->mixer_mask;
    mixer &= 0x3F;

    if ( this->p_write != nullptr ) {
        for ( uint8_t i = 0; i <= 0xF; i++ ) {

            if ( ( this->slot1.psg_reg.flags_addr & (1<<i) ) != 0 ) {

                this->p_write(i, (i==0x7) ? mixer : this->slot1.psg_reg.data[i], this->p_write_context);

            } else if ( ( masked_flags_addr & (1<<i) ) != 0 ) {

                this->p_write(i, (i==0x7) ? mixer : this->slot0.psg_reg.data[i], this->p_write_context);

            } else {
            }
        }
    }

    this->slot0.psg_reg.flags_addr = 0;
    this->slot0.psg_reg.flags_mixer = 0;
    this->slot1.psg_reg.flags_addr = 0;
    this->slot1.psg_reg.flags_mixer = 0;

    if ( this->slot1.gl_info.sys_status.CTRL_STAT != this->slot1.gl_info.sys_status.CTRL_STAT_PRE ) {

        if ( this->slot1.gl_info.sys_status.CTRL_STAT != PsgCtrl::CTRL_STAT_PLAY ) {

            this->slot0.psg_reg.data[0x7] &= ~this->mixer_mask;
            this->slot0.psg_reg.data[0x7] |= 0x3F&this->mixer_mask;
            this->reg_mask = 0;
            this->mixer_mask = 0;
        }
    }
}

void PsginoZ::Reset() {

    PsgCtrl::reset(this->slot1);
    Psgino::Reset();
}
