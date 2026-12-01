package br.ufpr.elevador

import org.json.JSONException
import org.json.JSONObject

enum class Motion { INICIANDO, PARADO, SUBINDO, DESCENDO, ERRO }

enum class Origin { APP, BOTAO }

data class ElevatorState(
    val motion: Motion,
    val floor: Int?,
    val target: Int?,
    val origin: Origin?,
    val seq: Long
) {
    val isMoving: Boolean
        get() = motion == Motion.SUBINDO || motion == Motion.DESCENDO

    companion object {
        fun parse(json: String): ElevatorState? = try {
            val obj = JSONObject(json)
            val motion = enumOrNull<Motion>(obj.optString("estado"))
            if (motion == null || !obj.has("seq")) {
                null
            } else {
                ElevatorState(
                    motion = motion,
                    floor = obj.optIntOrNull("andar"),
                    target = obj.optIntOrNull("destino"),
                    origin = if (obj.isNull("origem")) null else enumOrNull<Origin>(obj.optString("origem")),
                    seq = obj.getLong("seq")
                )
            }
        } catch (_: JSONException) {
            null
        }
    }
}

internal inline fun <reified T : Enum<T>> enumOrNull(name: String): T? =
    enumValues<T>().firstOrNull { it.name == name }

internal fun JSONObject.optIntOrNull(key: String): Int? =
    if (!has(key) || isNull(key)) null else optInt(key, -1).takeIf { it >= 0 }
