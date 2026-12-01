package br.ufpr.elevador

import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

class ParsingTest {

    @Test
    fun parsesStoppedState() {
        val s = ElevatorState.parse("""{"estado":"PARADO","andar":0,"destino":null,"origem":"APP","seq":12}""")!!
        assertEquals(Motion.PARADO, s.motion)
        assertEquals(0, s.floor)
        assertNull(s.target)
        assertEquals(Origin.APP, s.origin)
        assertEquals(12L, s.seq)
    }

    @Test
    fun parsesMovingStateWithNullFloor() {
        val s = ElevatorState.parse("""{"estado":"SUBINDO","andar":null,"destino":1,"origem":"BOTAO","seq":13}""")!!
        assertTrue(s.isMoving)
        assertNull(s.floor)
        assertEquals(1, s.target)
        assertEquals(Origin.BOTAO, s.origin)
    }

    @Test
    fun rejectsInvalidState() {
        assertNull(ElevatorState.parse("not json"))
        assertNull(ElevatorState.parse("""{"estado":"VOANDO","andar":0,"seq":1}"""))
        assertNull(ElevatorState.parse("""{"estado":"PARADO","andar":0}"""))
    }

    @Test
    fun parsesResponse() {
        val r = CallResponse.parse("""{"id":"abc","andar":1,"resultado":"OCUPADO"}""")!!
        assertEquals("abc", r.id)
        assertEquals(1, r.floor)
        assertEquals(CallResult.OCUPADO, r.result)
    }

    @Test
    fun rejectsInvalidResponse() {
        assertNull(CallResponse.parse("{}"))
        assertNull(CallResponse.parse("""{"id":"x","resultado":"TALVEZ"}"""))
    }
}
