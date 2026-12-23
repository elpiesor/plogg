/*
 * Copyright (C) 2016 -- 2019 Anton Filimonov and other contributors
 *
 * This file is part of klogg.
 *
 * klogg is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * klogg is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with klogg.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "version.h"

#include "plogg_version.h"

QLatin1String ploggVersion()
{
    return QLatin1String( PLOGG_VERSION );
}

QLatin1String ploggBuildDate()
{
    return QLatin1String( PLOGG_DATE );
}

QLatin1String ploggCommit()
{
    return QLatin1String( PLOGG_COMMIT );
}

QLatin1String ploggGitVersion()
{
    return QLatin1String( PLOGG_GIT_VERSION );
}
