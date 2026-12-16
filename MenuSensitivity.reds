public static native func MenuSens_SetScale(scale: Uint32) -> Void
public static native func MenuSens_NotifyCameraLook() -> Void

@wrapMethod(PlayerPuppet)
protected cb func OnAction(action: ListenerAction, consumer: ListenerActionConsumer) -> Bool {
  let result = wrappedMethod(action, consumer);
  let actionName = NameToString(ListenerAction.GetName(action));
  if Equals(actionName, "CameraMouseX") || Equals(actionName, "CameraMouseY") {
    let val = ListenerAction.GetValue(action);
    if val != 0.0 {
      MenuSens_NotifyCameraLook();
    }
  }
  return result;
}
