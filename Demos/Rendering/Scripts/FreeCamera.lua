local FreeCamera =
{
    moveSpeed = 4,
    runFactor = 3,
    mouseSensitivity = 0.12,
    yaw = 0,
    pitch = 0,
    lastMouseX = 0,
    lastMouseY = 0,
    looking = false
}

function FreeCamera:OnStart()
    self.transform = self.owner:GetTransform()

    local forward = self.transform:GetForward()
    self.yaw = math.deg(math.atan(forward.x, forward.z))
    self.pitch = math.deg(math.asin(-forward.y))

    local mouse = Inputs.GetMousePos()
    self.lastMouseX = mouse.x
    self.lastMouseY = mouse.y

    Debug.Log("W A S D: move, Q E: down and up, LEFT SHIFT: faster, RIGHT MOUSE BUTTON: look around")
end

function FreeCamera:OnUpdate(deltaTime)
    local mouse = Inputs.GetMousePos()

    -- The cursor is hidden and kept in the window while the right button is held.
    if Inputs.GetMouseButtonDown(MouseButton.BUTTON_RIGHT) then
        Inputs.LockMouse()
    end

    if Inputs.GetMouseButtonUp(MouseButton.BUTTON_RIGHT) then
        Inputs.UnlockMouse()
    end

    if Inputs.GetMouseButton(MouseButton.BUTTON_RIGHT) then
        -- The first frame only records the mouse position, the cursor may jump when it gets hidden.
        if self.looking then
            self.yaw = self.yaw - (mouse.x - self.lastMouseX) * self.mouseSensitivity
            self.pitch = math.max(-89, math.min(89, self.pitch + (mouse.y - self.lastMouseY) * self.mouseSensitivity))
            self.transform:SetRotation(Quaternion.new(Vector3.new(self.pitch, self.yaw, 0)))
        end

        self.looking = true
    else
        self.looking = false
    end

    self.lastMouseX = mouse.x
    self.lastMouseY = mouse.y

    local distance = self.moveSpeed * deltaTime

    if Inputs.GetKey(Key.LEFT_SHIFT) then
        distance = distance * self.runFactor
    end

    local position = self.transform:GetPosition()
    local forward = self.transform:GetForward()
    local right = self.transform:GetRight()

    if Inputs.GetKey(Key.W) then
        position = position + forward * distance
    end

    if Inputs.GetKey(Key.S) then
        position = position - forward * distance
    end

    -- Same convention as the camera of the editor: the right vector of a transform points to the left of the screen.
    if Inputs.GetKey(Key.A) then
        position = position + right * distance
    end

    if Inputs.GetKey(Key.D) then
        position = position - right * distance
    end

    if Inputs.GetKey(Key.E) then
        position = position + Vector3.new(0, distance, 0)
    end

    if Inputs.GetKey(Key.Q) then
        position = position - Vector3.new(0, distance, 0)
    end

    self.transform:SetPosition(position)
end

return FreeCamera
