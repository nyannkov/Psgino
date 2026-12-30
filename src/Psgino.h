/*
 * MIT License, see the LICENSE file for details.
 *
 * Copyright (c) 2023 nyannkov
 */
#ifndef PSGINO_H
#define PSGINO_H

#include "psg_ctrl/psg_ctrl.h"

#if defined(__cplusplus) && (__cplusplus >= 201402L)
#  define PSGINO_DEPRECATED(msg) [[deprecated(msg)]]
#else
#  define PSGINO_DEPRECATED(msg)
#endif

/**
 * @class Psgino
 * @brief A class for controlling PSG (Programmable Sound Generator) with MML (Music Macro Language) support.
 * 
 * This class provides methods to play and control sound using PSG, including setting MML commands,
 * adjusting playback speed, and handling sound generation.
 */
class Psgino {
public:
    using WriteCallback = void (*)(uint8_t addr, uint8_t data, void *user_data);
    using ResetCallback = void (*)(void *user_data);
    using UserCallback  = void (*)(uint8_t ch, int32_t params, void *user_data);

    using LegacyWriteCallback = void (*)(uint8_t addr, uint8_t data);
    using LegacyResetCallback = void (*)();
    using LegacyUserCallback  = void (*)(uint8_t ch, int32_t params);

    /**
     * @brief Default constructor for Psgino.
     */
    Psgino();

    /**
     * @brief Parameterized constructor for Psgino.
     * 
     * @param write Function pointer for writing data to the PSG.
     * @param reset Function pointer for resetting the PSG.
     * @param user_data User-defined context pointer passed to `write` and `reset` callbacks (may be nullptr).
     * @param fs_clock The system clock frequency of the PSG.
     * @param proc_freq The processing frequency in Hertz (Hz), default is `PsgCtrl::DEFAULT_PROC_FREQ`.
     * 
     * The `reset` function pointer, if provided, will be called during the execution of the `Reset()` method.
     * Register this function if you want to perform a hardware reset of the PSG during `Reset()`.
     */
    Psgino(
            WriteCallback write,
            ResetCallback reset,
            void *user_data,
            float fs_clock,
            uint16_t proc_freq = PsgCtrl::DEFAULT_PROC_FREQ
    );

    /**
     * @brief Parameterized constructor for Psgino.
     * 
     * @param write Function pointer for writing data to the PSG.
     * @param fs_clock The system clock frequency of the PSG.
     * @param proc_freq The processing frequency in Hertz (Hz), default is `PsgCtrl::DEFAULT_PROC_FREQ`.
     * @param reset Function pointer for resetting the PSG (default is nullptr).
     * 
     * The `reset` function pointer, if provided, will be called during the execution of the `Reset()` method.
     * Register this function if you want to perform a hardware reset of the PSG during `Reset()`.
     */
    PSGINO_DEPRECATED("Use Psgino(WriteCallback, ResetCallback, void*, float, uint16_t) instead; will be removed in v2.0.0.")
    Psgino(
            LegacyWriteCallback write,
            float fs_clock,
            uint16_t proc_freq = PsgCtrl::DEFAULT_PROC_FREQ,
            LegacyResetCallback reset = nullptr
    );

    /**
     * @brief Sets the MML string for playback.
     * 
     * @param mml The MML string to be processed.
     * @param mode Mode for MML processing (default is 0).
     * 
     * For details on the `mode` parameter, refer to the M command in the Header command section of MML.md.
     */
    void SetMML(const char *mml, uint16_t mode = 0);

    /**
     * @brief Starts playback of the MML string.
     */
    void Play();

    /**
     * @brief Stops playback of the MML string.
     */
    void Stop();

    /**
     * @brief Enumeration for the playback status.
     */
    enum PlayStatus {
        PlayStop, ///< Playback has stopped.
        Playing,  ///< Playback is in progress.
        PlayEnd   ///< Playback has ended.
    };

    /**
     * @brief Gets the current playback status.
     * 
     * @return Current playback status.
     */
    PlayStatus GetStatus() const;


    /**
     * @brief Sets a user-defined callback function.
     * 
     * This callback function is executed when the @C command within the MML is decoded.
     * 
     * @param cb Function pointer for the user callback.
     * @param user_data User-defined context pointer passed to `cb` callbacks (may be nullptr).
     */
    void SetUserCallback(UserCallback cb, void *user_data);

    /**
     * @brief Sets a user-defined callback function.
     * 
     * This callback function is executed when the @C command within the MML is decoded.
     * 
     * @param cb Function pointer for the user callback.
     */
    PSGINO_DEPRECATED("Use SetUserCallback(UserCallback, void *) instead; will be removed in v2.0.0.")
    void SetUserCallback(LegacyUserCallback cb);

    /**
     * @brief Completes or exits the primary loop of the PSG processing.
     * 
     * This function controls the behavior when reaching the end of a primary loop in an MML sequence. The behavior differs based on the value of the `force` parameter:
     * - If `force` is `false`, when playback reaches the loop's end `]`, the loop termination process will be performed.
     *   In this case, the remaining loop count will be set to 1, and playback will return to the loop's start `[`.
     * - If `force` is `true`, playback will exit the loop upon reaching the loop's end `]`.
     *   Additionally, if a break symbol `|` is detected within the loop, playback will also exit the loop.
     * 
     * Note: When `force` is `true`, executing this function between the break symbol `|` and the loop's end `]` may lead to an unintended melody sequence.
     *       Therefore, it's recommended to adjust the timing of this function's execution using MML callback functions, such as the `@C` command.
     *
     * @param force Determines whether to forcefully exit the primary loop (`true`) or not (`false`).
     */
    void FinishPrimaryLoop(bool force = false);

    /**
     * @brief Sets the speed factor for playback.
     * 
     * The tempo can be adjusted using the `speed_factor`. The unit of `speed_factor` is percent (%).
     * The minimum value is 20% and the maximum value is 500%.
     * 
     * @param speed_factor The speed factor to be set.
     * 
     * @note If this function is called during playback and the `speed_factor` is set too high,
     * it may cause timing discrepancies between the channels.
     */
    void SetSpeedFactor(uint16_t speed_factor);

    /**
     * @brief Gets the current speed factor for playback.
     * @return The speed factor in percent (%).
     */
    uint16_t GetSpeedFactor() const;

    /**
     * @brief Shifts the frequency of the sound.
     * 
     * The `shift_degrees` parameter can range from -1800 degrees to 1800 degrees. 
     * 
     * Setting `shift_degrees` to 360 degrees will raise the pitch by one octave, while setting it to -360 degrees will lower the pitch by one octave.
     * 
     * @param shift_degrees The amount to shift the frequency, in degrees.
     */
    void ShiftFrequency(int16_t shift_degrees);

    /**
     * @brief Gets the current frequency shift for playback.
     * @return The frequency shift in degrees.
     */
    int16_t GetFrequencyShiftDegrees() const;

    /**
     * @brief Initializes the PSG with the given parameters.
     * 
     * @param write Function pointer for writing data to the PSG.
     * @param reset Function pointer for resetting the PSG.
     * @param user_data User-defined context pointer passed to `write` and `reset` callbacks (may be nullptr).
     * @param fs_clock The system clock frequency of the PSG.
     * @param proc_freq The processing frequency in Hertz (Hz), default is `PsgCtrl::DEFAULT_PROC_FREQ`.
     * 
     * The `reset` function pointer, if provided, will be called during the execution of the `Reset()` method.
     * Register this function if you want to perform a hardware reset of the PSG during `Reset()`.
     */
    virtual void Initialize(
            WriteCallback write,
            ResetCallback reset,
            void *user_data,
            float fs_clock,
            uint16_t proc_freq = PsgCtrl::DEFAULT_PROC_FREQ
    );

    /**
     * @brief Initializes the PSG with the given parameters.
     * 
     * @param write Function pointer for writing data to the PSG.
     * @param fs_clock The system clock frequency of the PSG.
     * @param proc_freq The processing frequency in Hertz (Hz), default is `PsgCtrl::DEFAULT_PROC_FREQ`.
     * @param reset Function pointer for resetting the PSG (default is nullptr).
     * 
     * The `reset` function pointer, if provided, will be called during the execution of the `Reset()` method.
     * Register this function if you want to perform a hardware reset of the PSG during `Reset()`.
     */
    PSGINO_DEPRECATED("Use Initialize(WriteCallback, ResetCallback, void*, float, uint16_t) instead; will be removed in v2.0.0.")
    virtual void Initialize(
            LegacyWriteCallback write,
            float fs_clock,
            uint16_t proc_freq = PsgCtrl::DEFAULT_PROC_FREQ,
            LegacyResetCallback reset = nullptr
    );

    /**
     * @brief Processes the PSG operations.
     * 
     * This method should be called at the frequency specified by the `proc_freq` parameter
     * from the Psgino constructor or Initialize method, in Hertz (Hz).
     */
    virtual void Proc();

    /**
     * @brief Resets the PSG to its initial state.
     */
    virtual void Reset();

protected:
    /** 
     * @brief PSG control handler used for MML playback.
     */
    PsgCtrl::SLOT slot0;

    /** 
     * @brief Function pointer for writing data to the PSG.
     */
    WriteCallback p_write;

    /** 
     * @brief Context pointer passed to `p_write` (may be nullptr).
     */
    void *p_write_context;

    /** 
     * @brief Function pointer for resetting the PSG.
     */
    ResetCallback p_reset;

    /** 
     * @brief Context pointer passed to `p_reset` (may be nullptr).
     */
    void *p_reset_context;

private:
    /** 
     * @brief Channel information for channel 0 (Channel A).
     */
    PsgCtrl::CHANNEL_INFO ch0;

    /** 
     * @brief Channel information for channel 1 (Channel B).
     */
    PsgCtrl::CHANNEL_INFO ch1;

    /** 
     * @brief Channel information for channel 2 (Channel C).
     */
    PsgCtrl::CHANNEL_INFO ch2;
};

/**
 * @class PsginoZ
 * @brief A derived class from Psgino that provides additional functionality for sound effects (SE).
 * 
 * This class extends the Psgino class to handle sound effects separately from the main MML playback,
 * offering additional controls for SE-specific playback and processing.
 */
class PsginoZ : public Psgino {
public:
    /**
     * @brief Default constructor for PsginoZ.
     */
    PsginoZ();

    /**
     * @brief Parameterized constructor for PsginoZ.
     * 
     * @param write Function pointer for writing data to the PSG.
     * @param reset Function pointer for resetting the PSG.
     * @param user_data User-defined context pointer passed to `write` and `reset` callbacks (may be nullptr).
     * @param fs_clock The system clock frequency of the PSG.
     * @param proc_freq The processing frequency in Hertz (Hz), default is `PsgCtrl::DEFAULT_PROC_FREQ`.
     * 
     * The `reset` function pointer, if provided, will be called during the execution of the `Reset()` method.
     * Register this function if you want to perform a hardware reset of the PSG during `Reset()`.
     */
    PsginoZ(
            WriteCallback write,
            ResetCallback reset,
            void *user_data,
            float fs_clock,
            uint16_t proc_freq = PsgCtrl::DEFAULT_PROC_FREQ
    );

    /**
     * @brief Parameterized constructor for PsginoZ.
     * 
     * @param write Function pointer for writing data to the PSG.
     * @param fs_clock The system clock frequency of the PSG.
     * @param proc_freq The processing frequency in Hertz (Hz), default is `PsgCtrl::DEFAULT_PROC_FREQ`.
     * @param reset Function pointer for resetting the PSG (default is nullptr).
     * 
     * The `reset` function pointer, if provided, will be called during the execution of the `Reset()` method.
     * Register this function if you want to perform a hardware reset of the PSG during `Reset()`.
     */
    PSGINO_DEPRECATED("Use PsginoZ(WriteCallback, ResetCallback, void*, float, uint16_t) instead; will be removed in v2.0.0.")
    PsginoZ(
            LegacyWriteCallback write,
            float fs_clock,
            uint16_t proc_freq = PsgCtrl::DEFAULT_PROC_FREQ,
            LegacyResetCallback reset = nullptr
    );

    /**
     * @brief Sets the MML string specifically for sound effects (SE).
     * 
     * @param mml The MML string to be used for SE processing.
     * @param mode The mode for SE MML processing (default is 0).
     * 
     * @note Only one channel can be used for SE MML (single note only). 
     * SE playback utilizes Channel 2 (Channel C).
     */
    void SetSeMML(const char *mml, uint16_t mode = 0);

    /**
     * @brief Starts playback of the SE MML string.
     */
    void PlaySe();

    /**
     * @brief Stops playback of the SE MML string.
     */
    void StopSe();

    /**
     * @brief Gets the current playback status of the SE.
     * 
     * @return Current SE playback status.
     */
    PlayStatus GetSeStatus() const;


    /**
     * @brief Sets a user-defined callback function specifically for SE.
     * 
     * This callback function is executed when the @C command within the MML is decoded.
     * 
     * @param cb Function pointer for the user callback.
     * @param user_data User-defined context pointer passed to `cb` callbacks (may be nullptr).
     */
    void SetSeUserCallback(UserCallback cb, void *user_data);

    /**
     * @brief Sets a user-defined callback function specifically for SE.
     * 
     * This callback function is executed when the @C command within the MML is decoded.
     * 
     * @param cb Function pointer for the user callback.
     */
    PSGINO_DEPRECATED("Use SetSeUserCallback(UserCallback, void *) instead; will be removed in v2.0.0.")
    void SetSeUserCallback(LegacyUserCallback cb);

    /**
     * @brief Sets the speed factor specifically for SE playback.
     * 
     * The tempo can be adjusted using the `speed_factor`. The unit of `speed_factor` is percent (%).
     * The minimum value is 20% and the maximum value is 500%.
     * 
     * @param speed_factor The speed factor to be set.
     * 
     * @note If this function is called during playback and the `speed_factor` is set too high,
     * it may cause timing discrepancies between the channels.
     */
    void SetSeSpeedFactor(uint16_t speed_factor);

    /**
     * @brief Gets the current speed factor for SE playback.
     * @return The speed factor in percent (%).
     */
    uint16_t GetSeSpeedFactor() const;

    /**
     * @brief Shifts the frequency of the SE sound.
     * 
     * The `shift_degrees` parameter can range from -1800 degrees to 1800 degrees. 
     * 
     * Setting `shift_degrees` to 360 degrees will raise the pitch by one octave, while setting it to -360 degrees will lower the pitch by one octave.
     * 
     * @param shift_degrees The amount to shift the frequency, in degrees.
     */
    void ShiftSeFrequency(int16_t shift_degrees);

    /**
     * @brief Gets the current frequency shift for SE playback.
     * @return The frequency shift in degrees.
     */
    int16_t GetSeFrequencyShiftDegrees() const;

    /**
     * @brief Initializes the PSG with the given parameters, specifically for SE.
     * 
     * @param write Function pointer for writing data to the PSG.
     * @param reset Function pointer for resetting the PSG.
     * @param user_data User-defined context pointer passed to `write` and `reset` callbacks (may be nullptr).
     * @param fs_clock The system clock frequency of the PSG.
     * @param proc_freq The processing frequency in Hertz (Hz), default is `PsgCtrl::DEFAULT_PROC_FREQ`.
     * 
     * The `reset` function pointer, if provided, will be called during the execution of the `Reset()` method.
     * Register this function if you want to perform a hardware reset of the PSG during `Reset()`.
     */
    void Initialize(
            WriteCallback write,
            ResetCallback reset,
            void *user_data,
            float fs_clock,
            uint16_t proc_freq = PsgCtrl::DEFAULT_PROC_FREQ
    ) override;

    /**
     * @brief Initializes the PSG with the given parameters, specifically for SE.
     * 
     * @param write Function pointer for writing data to the PSG.
     * @param fs_clock The system clock frequency of the PSG.
     * @param proc_freq The processing frequency in Hertz (Hz), default is `PsgCtrl::DEFAULT_PROC_FREQ`.
     * @param reset Function pointer for resetting the PSG (default is nullptr).
     * 
     * The `reset` function pointer, if provided, will be called during the execution of the `Reset()` method.
     * Register this function if you want to perform a hardware reset of the PSG during `Reset()`.
     */
    PSGINO_DEPRECATED("Use Initialize(WriteCallback, ResetCallback, void*, float, uint16_t) instead; will be removed in v2.0.0.")
    void Initialize(
            LegacyWriteCallback write,
            float fs_clock,
            uint16_t proc_freq = PsgCtrl::DEFAULT_PROC_FREQ,
            LegacyResetCallback reset = nullptr
    ) override;

    /**
     * @brief Processes the PSG operations, including SE processing.
     * 
     * This method should be called at the frequency specified by the `proc_freq` parameter
     * from the Psgino constructor or Initialize method, in Hertz (Hz).
     */
    void Proc() override;

    /**
     * @brief Resets the PSG to its initial state, including resetting SE-specific states.
     */
    void Reset() override;

private:
    /** 
     * @brief PSG control handler used for SE MML playback.
     */
    PsgCtrl::SLOT slot1;

    /** 
     * @brief Channel information for SE.
     * 
     * Although named `ch0_se`, this corresponds to Channel 2 (Channel C) of the PSG.
     */
    PsgCtrl::CHANNEL_INFO ch0_se;

    /** 
     * @brief Register mask for SE processing.
     */
    uint16_t reg_mask;

    /** 
     * @brief Mixer mask for SE processing.
     */
    uint8_t mixer_mask;
};

#endif/*PSGINO_H*/
