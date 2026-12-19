local Flicker =
{
    amount = 0.2,
    speed = 7,
    time = 0
}

function Flicker:OnStart()
    self.light = self.owner:GetPointLight()
    self.intensity = self.light:GetIntensity()
    self.time = math.random() * 100
end

function Flicker:OnUpdate(deltaTime)
    self.time = self.time + deltaTime * self.speed

    -- Three waves of different speeds give an irregular flame.
    local flame = math.sin(self.time) * 0.5 + math.sin(self.time * 2.3 + 1.7) * 0.3 + math.sin(self.time * 5.1 + 0.4) * 0.2

    self.light:SetIntensity(self.intensity * (1 + flame * self.amount))
end

return Flicker
