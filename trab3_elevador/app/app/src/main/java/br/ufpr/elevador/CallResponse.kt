package br.ufpr.elevador

import org.json.JSONException
import org.json.JSONObject

enum class CallResult { ACEITA, JA_NO_ANDAR, OCUPADO, INVALIDA, INDISPONIVEL }

data class CallResponse(val id: String, val floor: Int?, val result: CallResult) {
    companion object {
        fun parse(json: String): CallResponse? = try {
            val obj = JSONObject(json)
            val id = obj.optString("id")
            val result = enumOrNull<CallResult>(obj.optString("resultado"))
            if (id.isEmpty() || result == null) null else CallResponse(id, obj.optIntOrNull("andar"), result)
        } catch (_: JSONException) {
            null
        }
    }
}
