package de.mbcneo.android

// Own table of the track layout types (TODO 7.R3, 22.11.2026): only what is needed to read and show a layout file of
// a CS2/CS3 - type name, number of positions, connection points (x, y, direction in rad; point = centre - anchor)
// and label offset (x, y, -, angle); for the Gleisraster (CS3 "stellpult") its connection points, rotation offset and
// size. No symbol numbers; with a CS3 its own table replaces this one (Cs3WebAssets).
object OwnTypes {
    private fun t(
        states: Int,
        label: FloatArray?,
        an: List<FloatArray> = emptyList(),
        anS: List<FloatArray> = emptyList(),
        rotS: Float = 0f,
        sizeS: FloatArray? = null,
    ) = LayoutType("", states, an, label, anS, rotS, sizeS)

    private fun p(vararg v: Float) = v

    val TABLE: Map<String, LayoutType> = mapOf(
        "std_rot_gruen" to t(2, p(35f, -20f, 0f, 0f)),
        "std_rot" to t(1, p(35f, -20f, 0f, 0f)),
        "std_gruen" to t(1, p(35f, 25f, 0f, 0f)),
        "entkupplungsgleis" to t(
            1,
            p(35f, -24f, 0f, 0f),
            an = listOf(
                p(21f, 0f, 4.712389f), p(-21f, 0f, 1.570796f),
            ),
            anS = listOf(
                p(35f, 0f, 3.141593f), p(-35f, 0f, 6.283185f),
            ),
        ),
        "entkupplungsgleis_1" to t(
            2,
            p(35f, -24f, 0f, 0f),
            an = listOf(
                p(21f, 0f, 4.712389f), p(-21f, 0f, 1.570796f),
            ),
            anS = listOf(
                p(35f, 0f, 3.141593f), p(-35f, 0f, 6.283185f),
            ),
        ),
        "rechtsweiche" to t(
            2,
            p(35f, -18f, 2f, 0f),
            an = listOf(
                p(0f, 28f, 6.283185f), p(-14f, 23f, 0.5236f), p(0f, -27f, 3.141593f),
            ),
            anS = listOf(
                p(0f, 35f, 4.712389f), p(-35f, 0f, 6.283185f), p(0f, -35f, 1.570796f),
            ),
        ),
        "linksweiche" to t(
            2,
            p(35f, 18f, 6f, 0f),
            an = listOf(
                p(0f, 28f, 6.283185f), p(0f, -27f, 3.141593f), p(14f, 23f, -0.5236f),
            ),
            anS = listOf(
                p(0f, 35f, 4.712389f), p(0f, -35f, 1.570796f), p(35f, 0f, 3.141593f),
            ),
        ),
        "y_weiche" to t(
            2,
            p(35f, -18f, 0f, 0f),
            an = listOf(
                p(-14f, 23f, 0.5236f), p(0f, -27f, 3.141593f), p(14f, 23f, -0.5236f),
            ),
            anS = listOf(
                p(-35f, 0f, 6.283185f), p(0f, -35f, 1.570796f), p(35f, 0f, -3.141593f),
            ),
        ),
        "k84_ausgang" to t(2, p(35f, -20f, 0f, 0f)),
        "k84_doppelausgang" to t(4, p(35f, -20f, 0f, 0f)),
        "dreiwegweiche" to t(
            3,
            p(35f, -18f, -36f, 0f),
            an = listOf(
                p(0f, 28f, 6.283185f), p(-14f, 23f, 0.5236f), p(0f, -27f, 3.141593f), p(14f, 23f, -0.5236f),
            ),
            anS = listOf(
                p(0f, 35f, 4.712389f), p(-35f, 0f, 6.283185f), p(0f, -35f, 1.570796f), p(35f, 0f, 3.141593f),
            ),
        ),
        "dkw_2antriebe" to t(
            4,
            p(35f, 26f, 0f, 0f),
            an = listOf(
                p(-7f, 25f, 0.261799f), p(-7f, -25f, 2.879793f), p(7f, -25f, 3.403392f), p(7f, 25f, -0.261799f),
            ),
            anS = listOf(
                p(-70f, -35f, 1.570796f), p(35f, 0f, 3.141593f), p(0f, 35f, 4.712389f), p(-105f, 0f, 6.283185f),
                p(-70f, 35f, 4.712389f), p(0f, -35f, 1.570796f),
            ),
            rotS = 90f,
            sizeS = p(140f, 70f),
        ),
        "dkw_1antrieb" to t(
            2,
            p(35f, 26f, 0f, 0f),
            an = listOf(
                p(-7f, 25f, 0.261799f), p(-7f, -25f, 2.879793f), p(7f, -25f, 3.403392f), p(7f, 25f, -0.261799f),
            ),
            anS = listOf(
                p(-70f, -35f, 1.570796f), p(35f, 0f, 3.141593f), p(0f, 35f, 4.712389f), p(-105f, 0f, 6.283185f),
                p(-70f, 35f, 4.712389f), p(0f, -35f, 1.570796f),
            ),
            rotS = 90f,
            sizeS = p(140f, 70f),
        ),
        "doppelweiche_links" to t(1, null),
        "doppelweiche_rechts" to t(1, null),
        "lichtsignal_HP01" to t(2, p(35f, -30f, 10f, 0f), rotS = 270f),
        "lichtsignal_HP02" to t(2, p(35f, -30f, 10f, 0f), rotS = 270f),
        "lichtsignal_HP012" to t(3, p(35f, -30f, 10f, 0f), rotS = 270f),
        "lichtsignal_HP012_SH01" to t(4, p(35f, -30f, 10f, 0f), rotS = 270f),
        "lichtsignal_SH01" to t(2, p(35f, -30f, 10f, 0f), rotS = 270f),
        "formsignal_HP01" to t(2, p(35f, -30f, 10f, 0f), rotS = 270f),
        "formsignal_HP02" to t(2, p(35f, -30f, 10f, 0f), rotS = 270f),
        "formsignal_HP012" to t(3, p(35f, -30f, 10f, 0f), rotS = 270f),
        "formsignal_HP012_SH01" to t(4, p(35f, -30f, 10f, 0f), rotS = 270f),
        "formsignal_SH01" to t(2, p(35f, -30f, 10f, 0f), rotS = 270f),
        "urc_lichtsignal_HP01" to t(2, p(35f, -30f, 10f, 0f), rotS = 270f),
        "urc_lichtsignal_HP012" to t(3, p(35f, -30f, 10f, 0f), rotS = 270f),
        "urc_lichtsignal_HP012_SH01" to t(4, p(35f, -30f, 10f, 0f), rotS = 270f),
        "urc_lichtsignal_SH01" to t(2, p(35f, -30f, 10f, 0f), rotS = 270f),
        "lichtvorsignal_VR012" to t(3, p(35f, -30f, 10f, 0f), rotS = 270f),
        "schiebebuehne" to t(4, p(35f, -24f, 0f, 0f)),
        "drehscheibe_alt" to t(4, p(35f, -20f, 0f, 0f)),
        "digitaldrehscheibe" to t(
            32,
            null,
            an = listOf(
                p(0f, 132f, 6.283185f), p(-17f, 131f, 0.1309f), p(-34f, 128f, 0.261799f), p(-51f, 122f, 0.392699f),
                p(-66f, 114f, 0.523599f), p(-80f, 105f, 0.654498f), p(-93f, 93f, 0.785398f), p(-105f, 80f, 0.916298f),
                p(-114f, 66f, 1.047198f), p(-122f, 51f, 1.178097f), p(-128f, 34f, 1.308997f), p(-131f, 17f, 1.439897f),
                p(-132f, 0f, 1.570796f), p(-131f, -17f, 1.701696f), p(-128f, -34f, 1.832596f), p(-122f, -51f, 1.963495f),
                p(-114f, -66f, 2.094395f), p(-105f, -80f, 2.225295f), p(-93f, -93f, 2.356194f), p(-80f, -105f, 2.487094f),
                p(-66f, -114f, 2.617994f), p(-51f, -122f, 2.748894f), p(-34f, -128f, 2.879793f), p(-17f, -131f, 3.010693f),
                p(0f, -132f, 3.141593f), p(17f, -131f, 3.272492f), p(34f, -128f, 3.403392f), p(51f, -122f, 3.534292f),
                p(66f, -114f, 3.665191f), p(80f, -105f, 3.796091f), p(93f, -93f, 3.926991f), p(105f, -80f, 4.057891f),
                p(114f, -66f, 4.18879f), p(122f, -51f, 4.31969f), p(128f, -34f, 4.45059f), p(131f, -17f, 4.581489f),
                p(132f, 0f, 4.712389f), p(131f, 17f, 4.843289f), p(128f, 34f, 4.974188f), p(122f, 51f, 5.105088f),
                p(114f, 66f, 5.235988f), p(105f, 80f, 5.366887f), p(93f, 93f, 5.497787f), p(80f, 105f, 5.628687f),
                p(66f, 114f, 5.759587f), p(51f, 122f, 5.890486f), p(34f, 128f, 6.021386f), p(17f, 131f, 6.152286f),
            ),
        ),
        "licht_str_lampe" to t(2, p(35f, -35f, 0f, 0f)),
        "licht_str_neon" to t(2, p(35f, -35f, 0f, 0f)),
        "licht_mast" to t(2, p(35f, -35f, 0f, 0f)),
        "licht_lampe" to t(2, p(35f, -35f, 0f, 0f)),
        "licht_neon" to t(2, p(35f, -35f, 0f, 0f)),
        "andreas" to t(2, p(35f, -30f, 0f, 0f)),
        "schranke" to t(2, p(35f, -20f, 0f, 0f)),
        "ueberwachungs_signal" to t(2, p(35f, -30f, 0f, 0f), rotS = 270f),
        "profi_formsignal_HP01" to t(2, p(35f, -30f, 10f, 0f), rotS = 270f),
        "profi_formsignal_HP012" to t(3, p(35f, -30f, 10f, 0f), rotS = 270f),
        "profi_formsignal_SH01" to t(2, p(35f, -30f, 10f, 0f), rotS = 270f),
        "profi_vorsignal_HP01" to t(2, p(35f, -30f, 10f, 0f), rotS = 270f),
        "profi_vorsignal_HP012" to t(3, p(35f, -30f, 10f, 0f), rotS = 270f),
        "urc_lichtvorsignal_HP012" to t(3, p(35f, -30f, 10f, 0f), rotS = 270f),
        "drehscheibe_mfx" to t(
            23,
            null,
            an = listOf(
                p(0f, 132f, 6.283185f), p(-27f, 129f, 0.20944f), p(-54f, 121f, 0.418879f), p(-78f, 107f, 0.628319f),
                p(-98f, 88f, 0.837758f), p(-114f, 66f, 1.047198f), p(-126f, 41f, 1.256637f), p(-131f, 14f, 1.466077f),
                p(-131f, -14f, 1.675516f), p(-126f, -41f, 1.884956f), p(-114f, -66f, 2.094395f), p(-98f, -88f, 2.303835f),
                p(-78f, -107f, 2.513274f), p(-54f, -121f, 2.722714f), p(-27f, -129f, 2.932153f), p(0f, -132f, 3.141593f),
                p(27f, -129f, 3.351032f), p(54f, -121f, 3.560472f), p(78f, -107f, 3.769911f), p(98f, -88f, 3.979351f),
                p(114f, -66f, 4.18879f), p(126f, -41f, 4.39823f), p(131f, -14f, 4.607669f), p(131f, 14f, 4.817109f),
                p(126f, 41f, 5.026548f), p(114f, 66f, 5.235988f), p(98f, 88f, 5.445427f), p(78f, 107f, 5.654867f),
                p(54f, 121f, 5.864306f), p(27f, 129f, 6.080502f),
            ),
        ),
        "sound_betrieb" to t(2, p(35f, -20f, 0f, 0f)),
        "sound_warn" to t(1, p(35f, -20f, 0f, 0f)),
        "sound_misc" to t(1, p(35f, -24f, 0f, 0f)),
        "keyboard_16" to t(2, null),
        "licht_park" to t(2, p(35f, -35f, 0f, 0f)),
        "profi_signallampe_4" to t(4, p(35f, -10f, 0f, 0f)),
        "signallampe_ge" to t(2, p(35f, -10f, 0f, -90f)),
        "signallampe_rt" to t(2, p(35f, -10f, 0f, -90f)),
        "signallampe_gn" to t(2, p(35f, -10f, 0f, -90f)),
        "signallampe_bl" to t(2, p(35f, -10f, 0f, -90f)),
        "licht_aussen" to t(2, p(35f, -35f, 0f, 0f)),
        "abfahrtsignal" to t(2, p(35f, -30f, 0f, 0f), rotS = 270f),
        "wartesignal" to t(2, p(35f, -30f, 0f, 0f), rotS = 270f),
        "hosentraeger" to t(
            2,
            p(35f, 30f, 0f, 0f),
            an = listOf(
                p(-13f, 27f, 6.283185f), p(-13f, -27f, 3.141593f), p(13f, -27f, 3.141593f), p(13f, 27f, 6.283185f),
            ),
            anS = listOf(
                p(-35f, 0f, 1.570796f), p(35f, 0f, 4.712389f), p(35f, 70f, 4.712389f), p(-35f, 70f, 1.570796f),
            ),
            rotS = 90f,
            sizeS = p(70f, 140f),
        ),
        "dkw_1antrieb_cs2" to t(
            2,
            null,
            an = listOf(
                p(-7f, 25f, 0.261799f), p(-7f, -25f, 2.879793f), p(7f, -25f, 3.403392f), p(7f, 25f, -0.261799f),
            ),
        ),
        "dkw_2antriebe_cs2" to t(
            4,
            null,
            an = listOf(
                p(-7f, 25f, 0.261799f), p(-7f, -25f, 2.879793f), p(7f, -25f, 3.403392f), p(7f, 25f, -0.261799f),
            ),
        ),
        "adresse_unbelegt" to t(2, null),
        "adresse_unbelegt_rot" to t(1, null),
        "adresse_unbelegt_gruen" to t(1, null),
        "gleisverweis" to t(
            0,
            p(35f, -25f, 0f, 0f),
            an = listOf(
                p(0f, -9f, 6.283185f),
            ),
            anS = listOf(
                p(0f, 35f, 4.712389f),
            ),
        ),
        "gleisdummy" to t(0, null),
        "gleisende" to t(0, null, an = listOf(p(0f, -9f, 3.141593f)), anS = listOf(p(0f, -35f, 1.570796f))),
        "ereignisverweis" to t(0, p(50f, -5f, 0f, -90f)),
        "freitext" to t(0, p(5f, 5f, 0f, -90f)),
        "andock_typ1" to t(1, null),
        "andock_typ2" to t(1, null),
        "uhrelement" to t(0, null),
        "webcamelement" to t(0, p(35f, -22f, 0f, -90f)),
        "gleistunnel" to t(
            1,
            null,
            an = listOf(
                p(0f, 30f, 6.283185f), p(0f, -30f, 3.141593f),
            ),
            anS = listOf(
                p(-35f, 0f, 6.283185f), p(35f, 0f, 3.141593f),
            ),
            rotS = 90f,
        ),
        "gleisbruecke" to t(
            1,
            null,
            an = listOf(
                p(0f, 28f, 6.283185f), p(0f, -27f, 3.141593f),
            ),
            anS = listOf(
                p(-35f, 0f, 6.283185f), p(35f, 0f, 3.141593f),
            ),
            rotS = 90f,
        ),
        "gleisbruecke_mitte" to t(1, null),
        "gleisverlauf" to t(
            1,
            null,
            an = listOf(
                p(0f, 9f, 6.283185f), p(0f, -9f, 3.141593f),
            ),
            anS = listOf(
                p(-35f, 0f, 6.283185f), p(35f, 0f, 3.141593f),
            ),
            rotS = 90f,
        ),
        "pultunterfuehrung" to t(1, null),
        "pultbruecke" to t(1, null),
        "pulttunnel" to t(1, null),
        "ds_16pos" to t(1, null, anS = listOf(p(-35f, 0f, 4.712389f))),
        "ds_24pos" to t(1, null, anS = listOf(p(-35f, 0f, 4.712389f))),
        "handbetrieb_artikel" to t(0, null),
        "s88startkontakt" to t(2, p(35f, -25f, 0f, 0f)),
        "s88endkontakt" to t(2, p(35f, -25f, 0f, 0f)),
        "s88kontaktgleis" to t(2, p(35f, -20f, 0f, 0f)),
        "s88reedkontakt" to t(2, p(35f, -15f, 0f, 0f)),
        "s88schaltgleis" to t(2, p(35f, -15f, 0f, 0f)),
        "s88schalter1" to t(2, p(35f, -25f, 0f, 0f)),
        "s88schalter2" to t(2, p(35f, -25f, 0f, 0f)),
        "s88notaus" to t(2, p(35f, -25f, 0f, 0f)),
        "s88schalter3" to t(2, p(35f, -25f, 0f, 0f)),
        "s88ausfahrkontakt" to t(2, p(35f, -25f, 0f, 0f)),
        "s88zuganzeige" to t(2, p(35f, -25f, 0f, 0f), sizeS = p(210f, 70f)),
        "s88tankendiesel" to t(2, p(35f, -25f, 0f, 0f)),
        "s88tankenkohle" to t(2, p(35f, -25f, 0f, 0f)),
        "s88tankensand" to t(2, p(35f, -25f, 0f, 0f)),
        "s88tankenwasser" to t(2, p(35f, -25f, 0f, 0f)),
        "s88_unbelegt" to t(1, null),
        "decoder_m" to t(8, null),
    )
}
