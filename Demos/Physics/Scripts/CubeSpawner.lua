local CubeSpawner =
{
    interval = 0.15,
    maximum = 300,
    burst = 25,
    area = 3.5,
    height = 10,
    speed = 10,
    size = 0.8,
    timer = 0
}

function CubeSpawner:OnStart()
    self.scene = Scenes.GetCurrentScene()
    self.model = Resources.GetModel(":Models\\Cube.fbx")
    self.materials = {}
    self.cubes = {}

    for _, color in ipairs({ "AmberLight", "Amber", "AmberDeep", "Blue", "BlueDeep" }) do
        self.materials[#self.materials + 1] = Resources.GetMaterial("Materials\\" .. color .. ".aemat")
    end

    Debug.Log("SPACE: drop a burst of cubes, R: remove all the cubes")
end

function CubeSpawner:OnUpdate(deltaTime)
    self.timer = self.timer + deltaTime

    if self.timer >= self.interval then
        self.timer = 0
        self:SpawnCube(self.height)
    end

    if Inputs.GetKeyDown(Key.SPACE) then
        self:SpawnBurst()
    end

    if Inputs.GetKeyDown(Key.R) then
        self:RemoveCubes()
    end
end

function CubeSpawner:SpawnCube(height)
    if #self.cubes >= self.maximum then
        return
    end

    local cube = self.scene:CreateActor("Cube", "")

    local transform = cube:GetTransform()
    transform:SetPosition(Vector3.new(Math.RandomFloat(-self.area, self.area), height, Math.RandomFloat(-self.area, self.area)))
    transform:SetRotation(Quaternion.new(Vector3.new(Math.RandomFloat(0, 360), Math.RandomFloat(0, 360), Math.RandomFloat(0, 360))))
    transform:SetScale(Vector3.new(self.size, self.size, self.size))

    cube:AddModelRenderer():SetModel(self.model)
    cube:AddMaterialRenderer():SetMaterial(0, self.materials[Math.RandomInt(1, #self.materials)])

    -- The cube leaves the spawn area fast enough to never overlap the next one.
    cube:AddPhysicalBox():SetLinearVelocity(Vector3.new(0, -self.speed, 0))

    self.cubes[#self.cubes + 1] = cube
end

function CubeSpawner:SpawnBurst()
    -- Each cube of the burst starts on its own level, two cubes at the same place would be pushed apart violently.
    for level = 1, self.burst do
        self:SpawnCube(self.height + level * self.size * 2)
    end
end

function CubeSpawner:RemoveCubes()
    for _, cube in ipairs(self.cubes) do
        cube:Destroy()
    end

    self.cubes = {}
end

return CubeSpawner
