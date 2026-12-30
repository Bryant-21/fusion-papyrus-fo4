Scriptname Fusion:SceneMoves extends Scene
{Attached to converted Starfield scenes: moves actors when a phase starts, for which Fallout 4's scenes have no action.}

Struct Move
    Int Phase
    ObjectReference MoverRef
    ReferenceAlias MoverAlias
    {Used when MoverRef is None.}
    ObjectReference TargetRef
    ReferenceAlias TargetAlias
    {Used when TargetRef is None.}
    Float Right
    Float Forward
    Float Up
EndStruct

Move[] Property Moves Auto Const Mandatory

Event OnPhaseBegin(Int auiPhaseIndex)
    ; The phase waits for this event. Held up, a scene is still running when its successor asks for the same actors, and
    ; Fallout 4 refuses that start.
    Var[] args = new Var[1]
    args[0] = auiPhaseIndex
    CallFunctionNoWait("MoveActors", args)
EndEvent

Function MoveActors(Int aiPhase)
    Int i = 0
    While i < Moves.Length
        If Moves[i].Phase == aiPhase
            ObjectReference mover = Pick(Moves[i].MoverRef, Moves[i].MoverAlias)
            ObjectReference target = Pick(Moves[i].TargetRef, Moves[i].TargetAlias)
            If mover && target
                Fusion:Starfield.MoveTo(mover, target, Moves[i].Right, Moves[i].Forward, Moves[i].Up, True, True)
            EndIf
        EndIf
        i += 1
    EndWhile
EndFunction

ObjectReference Function Pick(ObjectReference akRef, ReferenceAlias akAlias)
    If akRef || !akAlias
        Return akRef
    EndIf
    Return akAlias.GetReference()
EndFunction
