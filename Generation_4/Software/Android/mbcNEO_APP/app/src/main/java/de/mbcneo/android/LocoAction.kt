package de.mbcneo.android

sealed interface LocoAction {
    data class Speed(val step: Int) : LocoAction
    data class Function(val index: Int, val on: Boolean) : LocoAction
    data class Direction(val forward: Boolean) : LocoAction
}
